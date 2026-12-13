package main

import (
	"context"
	"crypto/sha256"
	"database/sql"
	"encoding/base64"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"sync"
	"time"

	"go.mau.fi/whatsmeow"
	"go.mau.fi/whatsmeow/proto/waCompanionReg"
	"go.mau.fi/whatsmeow/proto/waE2E"
	"go.mau.fi/whatsmeow/store"
	"go.mau.fi/whatsmeow/store/sqlstore"
	"go.mau.fi/whatsmeow/types"
	"go.mau.fi/whatsmeow/types/events"
	waLog "go.mau.fi/whatsmeow/util/log"
	"google.golang.org/protobuf/proto"
	"rsc.io/qr"
)

// quietLog keeps only errors. The rest may name people and phone numbers.
type quietLog struct{}

func (quietLog) Errorf(msg string, args ...any) {
	fmt.Fprintf(os.Stderr, "albatross-courier: "+msg+"\n", args...)
}
func (quietLog) Warnf(string, ...any)      {}
func (quietLog) Infof(string, ...any)      {}
func (quietLog) Debugf(string, ...any)     {}
func (l quietLog) Sub(string) waLog.Logger { return l }

// session is the link to WhatsApp and what is known from it.
type session struct {
	ctx  context.Context
	emit func(map[string]any)

	db        *sql.DB
	container *sqlstore.Container
	messages  *messages
	folder    string
	done      chan struct{}

	// Guards what follows. Nothing that waits for the net is done while held.
	mu      sync.Mutex
	client  *whatsmeow.Client
	state   string
	chat    string // The chat on the screen.
	around  string
	linking context.CancelFunc
	pending bool // A new list is on its way.
	// The files that are being fetched, by message.
	fetching map[string]bool
}

func newSession(ctx context.Context, folder string, emit func(map[string]any)) (*session, error) {
	// How it is listed among the linked devices on the phone.
	store.SetOSInfo("Albatross", [3]uint32{0, 1, 0})
	store.DeviceProps.PlatformType = waCompanionReg.DeviceProps_DESKTOP.Enum()

	db, err := openDatabase(filepath.Join(folder, "whatsapp.db"))
	if err != nil {
		return nil, err
	}
	container := sqlstore.NewWithDB(db, "sqlite", quietLog{})
	if err := container.Upgrade(ctx); err != nil {
		db.Close()
		return nil, err
	}
	kept, err := openMessages(filepath.Join(folder, "messages.db"))
	if err != nil {
		db.Close()
		return nil, err
	}
	s := &session{ctx: ctx, emit: emit, db: db, container: container, messages: kept,
		folder: folder, done: make(chan struct{}), state: "unlinked",
		fetching: map[string]bool{}}
	if err := s.newClient(); err != nil {
		s.close()
		return nil, err
	}
	go s.sweep()
	return s, nil
}

// newClient takes the linked device that is stored, or a new one.
func (s *session) newClient() error {
	device, err := s.container.GetFirstDevice(s.ctx)
	if err != nil {
		return err
	}
	client := whatsmeow.NewClient(device, quietLog{})
	client.AddEventHandler(s.handle)
	s.mu.Lock()
	s.client = client
	s.mu.Unlock()
	return nil
}

func (s *session) current() *whatsmeow.Client {
	s.mu.Lock()
	defer s.mu.Unlock()
	return s.client
}

func (s *session) linked() bool { return s.current().Store.ID != nil }

func (s *session) setState(state, picture string) {
	s.mu.Lock()
	s.state = state
	s.mu.Unlock()
	event := map[string]any{"event": "state", "state": state}
	if picture != "" {
		event["qr"] = picture
	}
	s.emit(event)
}

func (s *session) fail(text string) {
	s.emit(map[string]any{"event": "error", "text": text})
}

func (s *session) start() {
	if !s.linked() {
		s.setState("unlinked", "")
		return
	}
	s.setState("connecting", "")
	s.emitChats()
	client := s.current()
	if client.IsConnected() {
		if client.IsLoggedIn() {
			s.setState("connected", "")
		}
		return
	}
	// Also when there is no net now.
	client.InitialAutoReconnect = true
	go func() {
		err := client.Connect()
		if err != nil && !errors.Is(err, whatsmeow.ErrAlreadyConnected) {
			s.setState("offline", "")
			s.fail("No connection to WhatsApp.")
		}
	}()
}

// link shows a picture for the phone to read.
func (s *session) link() {
	if s.linked() {
		s.start()
		return
	}
	s.cancelLink()
	// A new client, as the old one may have been used for a given up attempt.
	s.current().Disconnect()
	if err := s.newClient(); err != nil {
		s.fail("WhatsApp could not be linked.")
		return
	}
	client := s.current()
	// Somebody is waiting for the code, so a missing net is told at once.
	client.InitialAutoReconnect = false
	ctx, cancel := context.WithCancel(s.ctx)
	s.mu.Lock()
	s.linking = cancel
	s.mu.Unlock()

	codes, err := client.GetQRChannel(ctx)
	if err != nil {
		s.fail("WhatsApp could not be linked.")
		return
	}
	s.setState("linking", "")
	go func() {
		if err := client.Connect(); err != nil {
			cancel()
			s.setState("unlinked", "")
			s.fail("No connection to WhatsApp.")
		}
	}()
	go func() {
		shown := false
		for item := range codes {
			if ctx.Err() != nil {
				return
			}
			switch item.Event {
			case whatsmeow.QRChannelEventCode:
				if picture, err := picture(item.Code); err == nil {
					s.setState("linking", picture)
					shown = true
				}
			case whatsmeow.QRChannelSuccess.Event:
				s.setState("connecting", "")
				return
			default:
				client.Disconnect()
				s.setState("unlinked", "")
				switch {
				case item.Event != whatsmeow.QRChannelTimeout.Event:
					s.fail("WhatsApp could not be linked.")
				case shown:
					s.fail("The code was not read in time. Try again.")
				default:
					s.fail("No connection to WhatsApp.")
				}
				return
			}
		}
	}()
}

// picture draws a code as a square that a camera reads.
func picture(text string) (string, error) {
	code, err := qr.Encode(text, qr.L)
	if err != nil {
		return "", err
	}
	code.Scale = 6
	return "data:image/png;base64," + base64.StdEncoding.EncodeToString(code.PNG()), nil
}

func (s *session) cancelLink() {
	s.mu.Lock()
	cancel := s.linking
	s.linking = nil
	s.mu.Unlock()
	if cancel != nil {
		cancel()
	}
}

// unlink ends the link and removes what has been kept.
func (s *session) unlink() {
	s.cancelLink()
	client := s.current()
	if client.Store.ID != nil {
		ctx, cancel := context.WithTimeout(s.ctx, 20*time.Second)
		defer cancel()
		// Tells the phone. Without a connection the keys are removed anyway.
		if err := client.Logout(ctx); err != nil {
			s.fail("Also remove Albatross under Linked devices on your phone.")
			client.Disconnect()
			client.Store.Delete(s.ctx)
		}
	}
	client.Disconnect()
	s.forget()
}

// forget clears the messages once there is no link.
func (s *session) forget() {
	s.messages.clear()
	os.RemoveAll(filepath.Join(s.folder, "media"))
	os.RemoveAll(filepath.Join(s.folder, "outgoing"))
	s.mu.Lock()
	s.chat = ""
	s.mu.Unlock()
	if err := s.newClient(); err != nil {
		s.fail("WhatsApp could not be started again.")
	}
	s.setState("unlinked", "")
}

func (s *session) stop() {
	s.cancelLink()
	s.closeChat()
	s.current().Disconnect()
}

func (s *session) close() {
	close(s.done)
	if client := s.current(); client != nil {
		client.Disconnect()
	}
	s.messages.close()
	s.db.Close()
}

// sweep removes disappearing messages when their time is up.
func (s *session) sweep() {
	tick := time.NewTicker(time.Minute)
	defer tick.Stop()
	for {
		removed := s.messages.purge(time.Now().Unix())
		s.prune()
		if removed {
			s.emitChats()
			s.emitMessages()
		}
		select {
		case <-s.done:
			return
		case <-tick.C:
		}
	}
}

// address is the one way a person or group is named here: WhatsApp also has
// hidden numbers ("lid") for the same people.
func (s *session) address(jid types.JID, other types.JID) types.JID {
	jid = jid.ToNonAD()
	if jid.Server != types.HiddenUserServer {
		return jid
	}
	known := other.ToNonAD()
	// A device that is not linked has no stores for these.
	if lids := s.current().Store.LIDs; known.Server != types.DefaultUserServer && lids != nil {
		if found, err := lids.GetPNForLID(s.ctx, jid); err == nil {
			known = found.ToNonAD()
		}
	}
	if known.Server != types.DefaultUserServer || known.User == "" {
		return jid
	}
	s.messages.move(jid.String(), known.String())
	return known
}

// isChat leaves out status updates, channels and such.
func isChat(jid types.JID) bool {
	return jid.Server == types.DefaultUserServer || jid.Server == types.HiddenUserServer ||
		jid.Server == types.GroupServer
}

// person is what to call somebody: the name in the phone's contacts, else what
// they call themselves, else the number.
func (s *session) person(jid types.JID) string {
	var info types.ContactInfo
	var err error
	if contacts := s.current().Store.Contacts; contacts != nil {
		info, err = contacts.GetContact(s.ctx, jid)
	}
	if err == nil && info.Found {
		for _, name := range []string{info.FullName, info.FirstName, info.BusinessName, info.PushName} {
			if name != "" {
				return name
			}
		}
	}
	if jid.Server == types.DefaultUserServer {
		return "+" + jid.User
	}
	if err == nil && info.RedactedPhone != "" {
		return info.RedactedPhone
	}
	return "Unknown"
}

func (s *session) chatName(jid types.JID, stored string) string {
	if jid.Server == types.GroupServer {
		if stored != "" {
			return stored
		}
		return "Group"
	}
	if name := s.person(jid); name[0] != '+' && name != "Unknown" {
		return name
	}
	if stored != "" {
		return stored
	}
	return s.person(jid)
}

func (s *session) listChats() []chat {
	list := s.messages.chats(time.Now().Unix())
	for i := range list {
		if jid, err := types.ParseJID(list[i].ID); err == nil {
			list[i].Name = s.chatName(jid, list[i].Name)
		}
	}
	return list
}

// emitChats sends the list, a moment later so that a flood makes one of it.
func (s *session) emitChats() {
	s.mu.Lock()
	defer s.mu.Unlock()
	if s.pending {
		return
	}
	s.pending = true
	time.AfterFunc(300*time.Millisecond, func() {
		s.mu.Lock()
		s.pending = false
		s.mu.Unlock()
		select {
		case <-s.done:
		default:
			s.emit(map[string]any{"event": "chats", "chats": s.listChats()})
		}
	})
}

func (s *session) emitMessages() {
	s.mu.Lock()
	open, around := s.chat, s.around
	s.mu.Unlock()
	if open == "" {
		return
	}
	jid, err := types.ParseJID(open)
	if err != nil {
		return
	}
	list := s.messages.history(open, around)
	for i := range list {
		s.show(&list[i])
	}
	if jid.Server == types.GroupServer {
		for i := range list {
			if sender, err := types.ParseJID(list[i].sender); err == nil && !list[i].Mine {
				list[i].Name = s.person(sender)
			}
		}
	}
	s.emit(map[string]any{"event": "messages", "chat": open, "messages": list})
}

func (s *session) open(chat, around string) {
	s.mu.Lock()
	if around != "" || chat != s.chat {
		s.around = around
	}
	s.chat = chat
	s.mu.Unlock()
	s.markRead(chat)
	s.emitMessages()
	s.emitChats()
}

func (s *session) closeChat() {
	s.mu.Lock()
	s.chat = ""
	s.around = ""
	s.mu.Unlock()
}

// markRead tells that the unread messages of a chat have been seen.
func (s *session) markRead(chat string) {
	unread := s.messages.unread(chat)
	s.messages.setUnread(chat, 0)
	jid, err := types.ParseJID(chat)
	client := s.current()
	if err != nil || len(unread) == 0 || !client.IsLoggedIn() {
		return
	}
	go func() {
		// Who has turned read receipts off tells only their own devices.
		kind := types.ReceiptTypeRead
		if client.GetPrivacySettings(s.ctx).ReadReceipts != types.PrivacySettingAll {
			kind = types.ReceiptTypeReadSelf
		}
		for sender, ids := range unread {
			from := types.EmptyJID
			if jid.Server == types.GroupServer {
				from, _ = types.ParseJID(sender)
			}
			client.MarkRead(s.ctx, ids, time.Now(), jid, from, kind)
		}
	}()
}

// outgoing is a new message of one's own, as it is stored.
func (s *session) outgoing(chat, words string) (types.JID, message, bool) {
	jid, err := types.ParseJID(chat)
	if err != nil || !isChat(jid) {
		return jid, message{}, false
	}
	msg := message{ID: s.current().GenerateMessageID(), Text: words, Time: time.Now().Unix(), Mine: true}
	// A chat with disappearing messages stays one.
	if expiry := s.messages.expiry(chat); expiry > 0 {
		msg.expires = msg.Time + expiry
	}
	return jid, msg, true
}

// context says after how long a message is to disappear.
func (s *session) context(chat string) *waE2E.ContextInfo {
	if expiry := s.messages.expiry(chat); expiry > 0 {
		return &waE2E.ContextInfo{Expiration: proto.Uint32(uint32(expiry))}
	}
	return nil
}

// shownAtOnce puts a message on the screen before it has got away.
func (s *session) shownAtOnce(chat string, msg message) {
	s.messages.add(chat, msg)
	s.messages.setUnread(chat, 0)
	s.emitMessages()
	s.emitChats()
}

// deliver sends a message, and marks it if it does not get away.
func (s *session) deliver(jid types.JID, chat string, sent message, msg *waE2E.Message) {
	client := s.current()
	if _, err := client.SendMessage(s.ctx, jid, msg, whatsmeow.SendRequestExtra{ID: sent.ID}); err != nil {
		s.notSent(chat, sent)
	}
}

func (s *session) notSent(chat string, sent message) {
	s.messages.setText(chat, sent.ID, "[Not sent] "+sent.Text)
	s.fail("The message was not sent.")
	s.emitMessages()
}

func (s *session) send(chat, text string) {
	jid, sent, ok := s.outgoing(chat, text)
	if !ok || text == "" {
		return
	}
	msg := &waE2E.Message{Conversation: proto.String(text)}
	if context := s.context(chat); context != nil {
		msg = &waE2E.Message{ExtendedTextMessage: &waE2E.ExtendedTextMessage{
			Text: proto.String(text), ContextInfo: context}}
	}
	s.shownAtOnce(chat, sent)
	go s.deliver(jid, chat, sent, msg)
}

// sendMedia uploads a JPEG and sends it.
func (s *session) sendMedia(chat string, data, thumb []byte, width, height uint32, caption string) {
	sum := sha256.Sum256(data)
	image := &waE2E.ImageMessage{
		Mimetype: proto.String("image/jpeg"), FileSHA256: sum[:], FileLength: proto.Uint64(uint64(len(data))),
		Width: proto.Uint32(width), Height: proto.Uint32(height), JPEGThumbnail: thumb,
		ContextInfo: s.context(chat),
	}
	if caption != "" {
		image.Caption = proto.String(caption)
	}
	msg := &waE2E.Message{ImageMessage: image}
	jid, sent, ok := s.outgoing(chat, words(msg))
	if !ok {
		return
	}
	sent.attachment = attached(msg)
	// Kept here, so that it shows without being fetched. The message is stored
	// first, or the file could be taken for one that nothing uses.
	s.messages.add(chat, sent)
	if err := s.keep(sent.attachment.file, data); err != nil {
		s.messages.delete(chat, sent.ID)
		s.fail("The picture could not be kept.")
		return
	}
	s.shownAtOnce(chat, sent)
	client := s.current()
	go func() {
		uploaded, err := client.Upload(s.ctx, data, whatsmeow.MediaImage)
		if err != nil {
			s.notSent(chat, sent)
			return
		}
		image.URL, image.DirectPath = proto.String(uploaded.URL), proto.String(uploaded.DirectPath)
		image.MediaKey, image.FileEncSHA256 = uploaded.MediaKey, uploaded.FileEncSHA256
		// So that it can be fetched again if the file here is removed.
		s.messages.edit(chat, sent.ID, "", true, sent.Text, attached(msg))
		s.deliver(jid, chat, sent, msg)
	}()
}

// received stores a message, new or from the history. It returns the chat, or
// an empty string if there was nothing to keep.
func (s *session) received(evt *events.Message, live bool) string {
	info := evt.Info
	other := info.SenderAlt
	if info.IsFromMe {
		other = info.RecipientAlt
	}
	if info.IsGroup {
		other = types.EmptyJID
	}
	jid := s.address(info.Chat, other)
	if !isChat(jid) {
		return ""
	}
	chat := jid.String()
	sender := s.address(info.Sender, info.SenderAlt).String()

	if protocol := evt.Message.GetProtocolMessage(); protocol != nil {
		target := protocol.GetKey().GetID()
		switch protocol.GetType() {
		case waE2E.ProtocolMessage_REVOKE:
			// In a group an admin may also remove what another wrote; the key
			// then says that it is not the remover's own.
			anyone := info.IsGroup && !protocol.GetKey().GetFromMe()
			s.messages.remove(chat, target, sender, info.IsFromMe, anyone)
			s.prune()
		case waE2E.ProtocolMessage_MESSAGE_EDIT:
			edited := protocol.GetEditedMessage()
			if text := words(edited); text != "" {
				s.messages.edit(chat, target, sender, info.IsFromMe, text, attached(edited))
			}
		case waE2E.ProtocolMessage_EPHEMERAL_SETTING:
			s.messages.setExpiry(chat, int64(protocol.GetEphemeralExpiration()))
		default:
			return ""
		}
		return chat
	}

	text := words(evt.Message)
	shown := attached(evt.Message)
	if evt.IsViewOnce {
		// Not kept: it is to be seen once, on the phone.
		shown = attachment{}
		text = "[View once message, open on your phone]"
	}
	if text == "" {
		return ""
	}
	msg := message{ID: info.ID, Text: text, Time: info.Timestamp.Unix(), Mine: info.IsFromMe,
		sender: sender, attachment: shown}
	if left := lifetime(evt.Message); left > 0 {
		msg.expires = msg.Time + left
		if msg.expires <= time.Now().Unix() {
			return ""
		}
	}
	s.mu.Lock()
	onScreen := s.chat == chat
	s.mu.Unlock()
	msg.unread = live && !msg.Mine
	if !s.messages.add(chat, msg) {
		return ""
	}
	if live {
		switch {
		case msg.Mine: // Answered from the phone, so it has been seen.
			s.messages.setUnread(chat, 0)
		case onScreen:
			s.messages.countUnread(chat)
			s.markRead(chat)
		default:
			s.messages.countUnread(chat)
		}
	}
	return chat
}

func (s *session) history(evt *events.HistorySync) {
	client := s.current()
	for _, conversation := range evt.Data.GetConversations() {
		jid, err := types.ParseJID(conversation.GetID())
		if err != nil {
			continue
		}
		other, _ := types.ParseJID(conversation.GetPnJID())
		named := s.address(jid, other)
		if !isChat(named) {
			continue
		}
		chat := named.String()
		when := int64(max(conversation.GetConversationTimestamp(), conversation.GetLastMsgTimestamp()))
		s.messages.touch(chat, when)
		if name := conversation.GetName(); name != "" {
			s.messages.setName(chat, name)
		} else {
			s.messages.setName(chat, conversation.GetDisplayName())
		}
		if conversation.EphemeralExpiration != nil {
			s.messages.setExpiry(chat, int64(conversation.GetEphemeralExpiration()))
		}
		if until := conversation.GetMuteEndTime(); conversation.MuteEndTime != nil {
			if until > 1<<40 { // Quiet for good.
				s.messages.setMuted(chat, -1)
			} else {
				s.messages.setMuted(chat, int64(until))
			}
		}
		for _, item := range conversation.GetMessages() {
			parsed, err := client.ParseWebMessage(jid, item.GetMessage())
			if err == nil {
				s.received(parsed, false)
			}
		}
		if unread := int(conversation.GetUnreadCount()); conversation.UnreadCount != nil {
			s.messages.setUnread(chat, unread)
			s.messages.markNewest(chat, unread)
		}
	}
	s.emitChats()
	s.emitMessages()
}

// nameGroup asks for the name of a group that came without one.
func (s *session) nameGroup(chat string) {
	jid, err := types.ParseJID(chat)
	client := s.current()
	if err != nil || jid.Server != types.GroupServer || s.messages.name(chat) != "" ||
		!client.IsLoggedIn() {
		return
	}
	go func() {
		if info, err := client.GetGroupInfo(s.ctx, jid); err == nil {
			s.messages.setName(chat, info.Name)
			s.emitChats()
		}
	}()
}

// handle is told everything that happens.
func (s *session) handle(event any) {
	switch evt := event.(type) {
	case *events.Connected:
		s.cancelLink()
		s.setState("connected", "")
		s.emitChats()
	case *events.Disconnected:
		if s.linked() {
			s.setState("connecting", "")
		}
	case *events.LoggedOut:
		// Not on the thread that tells, which the client needs to finish.
		go s.forget()
	case *events.StreamReplaced:
		s.setState("offline", "")
		s.fail("WhatsApp was opened elsewhere with the same link.")
	case *events.TemporaryBan:
		s.setState("offline", "")
		s.fail("WhatsApp has stopped this account for a while.")
	case *events.ClientOutdated:
		s.setState("offline", "")
		s.fail("WhatsApp asks for a newer version of Albatross.")
	case *events.Message:
		if chat := s.received(evt, true); chat != "" {
			s.nameGroup(chat)
			s.emitChats()
			s.mu.Lock()
			onScreen := s.chat == chat
			s.mu.Unlock()
			if onScreen {
				s.emitMessages()
			}
		}
	case *events.HistorySync:
		s.history(evt)
	case *events.Receipt:
		// Read on the phone or another of one's own devices.
		if evt.Type == types.ReceiptTypeReadSelf ||
			(evt.Type == types.ReceiptTypeRead && evt.IsFromMe) {
			s.messages.setUnread(s.address(evt.Chat, evt.SenderAlt).String(), 0)
			s.emitChats()
		}
	case *events.MarkChatAsRead:
		chat := s.address(evt.JID, types.EmptyJID).String()
		if evt.Action.GetRead() {
			s.messages.setUnread(chat, 0)
		} else {
			s.messages.setUnread(chat, 1)
		}
		s.emitChats()
	case *events.Mute:
		chat := s.address(evt.JID, types.EmptyJID).String()
		until := int64(0)
		if evt.Action.GetMuted() {
			until = evt.Action.GetMuteEndTimestamp()
			if until > 1<<40 {
				until /= 1000 // Given in thousandths.
			}
			if until <= 0 {
				until = -1
			}
		}
		s.messages.setMuted(chat, until)
		s.emitChats()
	case *events.DeleteForMe:
		s.messages.delete(s.address(evt.ChatJID, types.EmptyJID).String(), evt.MessageID)
		s.prune()
		s.emitChats()
		s.emitMessages()
	case *events.DeleteChat:
		s.messages.deleteChat(s.address(evt.JID, types.EmptyJID).String())
		s.prune()
		s.emitChats()
	case *events.Contact, *events.PushName, *events.GroupInfo:
		if info, ok := evt.(*events.GroupInfo); ok && info.Name != nil {
			s.messages.setName(info.JID.String(), info.Name.Name)
		}
		s.emitChats()
	}
}
