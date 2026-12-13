package main

// These tests make up the events WhatsApp would give. Nothing goes on the net.

import (
	"bytes"
	"context"
	"crypto/sha256"
	"encoding/base64"
	"encoding/json"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"testing"
	"time"

	"go.mau.fi/whatsmeow/proto/waCommon"
	"go.mau.fi/whatsmeow/proto/waE2E"
	"go.mau.fi/whatsmeow/proto/waHistorySync"
	"go.mau.fi/whatsmeow/proto/waWeb"
	"go.mau.fi/whatsmeow/types"
	"go.mau.fi/whatsmeow/types/events"
	"google.golang.org/protobuf/proto"
)

var (
	anna  = types.NewJID("46700000001", types.DefaultUserServer)
	bob   = types.NewJID("46700000002", types.DefaultUserServer)
	group = types.NewJID("123-456", types.GroupServer)
)

type recorded struct {
	mu   sync.Mutex
	list []map[string]any
}

func (r *recorded) emit(event map[string]any) {
	r.mu.Lock()
	defer r.mu.Unlock()
	r.list = append(r.list, event)
}

func testSession(t *testing.T) (*session, *recorded) {
	t.Helper()
	seen := &recorded{}
	s, err := newSession(context.Background(), t.TempDir(), seen.emit)
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(s.close)
	return s, seen
}

func incoming(chat, sender types.JID, id string, msg *waE2E.Message) *events.Message {
	return &events.Message{
		Info: types.MessageInfo{ID: id, Timestamp: time.Now(), MessageSource: types.MessageSource{
			Chat: chat, Sender: sender, IsGroup: chat.Server == types.GroupServer}},
		Message: msg,
	}
}

func text(words string) *waE2E.Message { return &waE2E.Message{Conversation: proto.String(words)} }

func only(t *testing.T, s *session) chat {
	t.Helper()
	list := s.listChats()
	if len(list) != 1 {
		t.Fatalf("expected one chat, got %+v", list)
	}
	return list[0]
}

func TestUnreadUntilTheChatIsOpened(t *testing.T) {
	s, _ := testSession(t)
	s.handle(incoming(anna, anna, "A1", text("Hello")))
	s.handle(incoming(anna, anna, "A2", text("Are you there?")))
	s.handle(incoming(anna, anna, "A2", text("Are you there?"))) // Sent twice.

	c := only(t, s)
	if c.Unread != 2 || c.Name != "+46700000001" || c.Last != "Are you there?" || c.Muted {
		t.Fatalf("%+v", c)
	}
	s.open(anna.String(), "")
	if unread := only(t, s).Unread; unread != 0 {
		t.Fatal("still unread:", unread)
	}
	// What comes while it is on the screen has been seen.
	s.handle(incoming(anna, anna, "A3", text("Good")))
	if unread := only(t, s).Unread; unread != 0 {
		t.Fatal("unread on the screen:", unread)
	}
	s.closeChat()
	s.handle(incoming(anna, anna, "A4", text("Bye")))
	if unread := only(t, s).Unread; unread != 1 {
		t.Fatal("not counted:", unread)
	}
	// Read on the phone.
	s.handle(&events.Receipt{Type: types.ReceiptTypeReadSelf,
		MessageSource: types.MessageSource{Chat: anna, Sender: anna}})
	if unread := only(t, s).Unread; unread != 0 {
		t.Fatal("read on the phone:", unread)
	}
}

func TestEditsAndRemovalsOnlyByTheWriter(t *testing.T) {
	s, _ := testSession(t)
	s.handle(incoming(group, anna, "G1", text("Meet at five")))

	protocol := func(kind waE2E.ProtocolMessage_Type, own bool, edited *waE2E.Message) *waE2E.Message {
		return &waE2E.Message{ProtocolMessage: &waE2E.ProtocolMessage{Type: kind.Enum(),
			Key:           &waCommon.MessageKey{ID: proto.String("G1"), FromMe: proto.Bool(own)},
			EditedMessage: edited}}
	}
	words := func() string { return s.messages.history(group.String(), "")[0].Text }

	s.handle(incoming(group, bob, "P1", protocol(waE2E.ProtocolMessage_MESSAGE_EDIT, true, text("Forged"))))
	if words() != "Meet at five" {
		t.Fatal("edited by another:", words())
	}
	s.handle(incoming(group, anna, "P2", protocol(waE2E.ProtocolMessage_MESSAGE_EDIT, true, text("Meet at six"))))
	if words() != "Meet at six" {
		t.Fatal("not edited:", words())
	}
	s.handle(incoming(group, anna, "P3", protocol(waE2E.ProtocolMessage_REVOKE, true, nil)))
	if words() != "[Deleted]" {
		t.Fatal("not removed:", words())
	}
}

func TestOnlyTextAndShortNotes(t *testing.T) {
	s, _ := testSession(t)
	s.handle(incoming(anna, anna, "1", &waE2E.Message{ImageMessage: &waE2E.ImageMessage{Caption: proto.String("The dog")}}))
	s.handle(incoming(anna, anna, "2", &waE2E.Message{AudioMessage: &waE2E.AudioMessage{PTT: proto.Bool(true)}}))
	s.handle(incoming(anna, anna, "3", &waE2E.Message{ReactionMessage: &waE2E.ReactionMessage{Text: proto.String("+")}}))
	once := incoming(anna, anna, "4", &waE2E.Message{ImageMessage: &waE2E.ImageMessage{}})
	once.IsViewOnce = true
	s.handle(once)
	// Status updates and channels are not chats.
	s.handle(incoming(types.StatusBroadcastJID, bob, "5", text("My day")))

	var got []string
	for _, msg := range s.messages.history(anna.String(), "") {
		got = append(got, msg.Text)
	}
	want := "[Photo] The dog|[Voice message]|[View once message, open on your phone]"
	if strings.Join(got, "|") != want {
		t.Fatal(got)
	}
	only(t, s)
}

func TestDisappearingMessagesDisappear(t *testing.T) {
	s, _ := testSession(t)
	short := &waE2E.Message{ExtendedTextMessage: &waE2E.ExtendedTextMessage{Text: proto.String("Secret"),
		ContextInfo: &waE2E.ContextInfo{Expiration: proto.Uint32(60)}}}
	s.handle(incoming(anna, anna, "E1", short))
	if only(t, s).Last != "Secret" {
		t.Fatal("not kept while it lasts")
	}
	if !s.messages.purge(time.Now().Add(2*time.Minute).Unix()) || only(t, s).Last != "" {
		t.Fatal("still there")
	}
	// Too old when it arrives.
	old := incoming(anna, anna, "E2", short)
	old.Info.Timestamp = time.Now().Add(-time.Hour)
	s.handle(old)
	if len(s.messages.history(anna.String(), "")) != 0 {
		t.Fatal("kept after its time")
	}
}

func TestHistoryFromThePhone(t *testing.T) {
	s, _ := testSession(t)
	now := uint64(time.Now().Unix())
	stored := func(id string, when uint64, words string) *waHistorySync.HistorySyncMsg {
		return &waHistorySync.HistorySyncMsg{Message: &waWeb.WebMessageInfo{
			Key:              &waCommon.MessageKey{RemoteJID: proto.String(anna.String()), ID: proto.String(id), FromMe: proto.Bool(false)},
			MessageTimestamp: proto.Uint64(when), Message: text(words)}}
	}
	s.handle(&events.HistorySync{Data: &waHistorySync.HistorySync{Conversations: []*waHistorySync.Conversation{{
		ID: proto.String(anna.String()), Name: proto.String("Anna"), ConversationTimestamp: proto.Uint64(now),
		UnreadCount: proto.Uint32(1), MuteEndTime: proto.Uint64(now + 3600),
		Messages: []*waHistorySync.HistorySyncMsg{stored("H2", now, "Second"), stored("H1", now-100, "First")},
	}}}})

	c := only(t, s)
	if c.Name != "Anna" || c.Unread != 1 || !c.Muted || c.Last != "Second" {
		t.Fatalf("%+v", c)
	}
	unread := s.messages.unread(anna.String())
	if len(unread) != 1 || len(unread[anna.String()]) != 1 || unread[anna.String()][0] != "H2" {
		t.Fatal("which are unread:", unread)
	}
}

func TestAHiddenNumberIsTheSamePerson(t *testing.T) {
	s, _ := testSession(t)
	hidden := types.NewJID("99999", types.HiddenUserServer)
	s.handle(incoming(hidden, hidden, "L1", text("First")))
	known := incoming(hidden, hidden, "L2", text("Second"))
	known.Info.SenderAlt = anna
	s.handle(known)

	c := only(t, s)
	if c.ID != anna.String() || c.Unread != 2 || len(s.messages.history(c.ID, "")) != 2 {
		t.Fatalf("%+v", c)
	}
}

func TestReachingBackToAMessage(t *testing.T) {
	s, _ := testSession(t)
	for i := 0; i < 300; i++ {
		msg := message{ID: "M" + string(rune('A'+i/26)) + string(rune('a'+i%26)), Text: "x", Time: int64(1000 + i)}
		s.messages.add(anna.String(), msg)
	}
	newest := s.messages.history(anna.String(), "")
	if len(newest) != shownMessages || newest[len(newest)-1].Time != 1299 {
		t.Fatal(len(newest))
	}
	back := s.messages.history(anna.String(), "MBa") // Number 26.
	if back[0].Time != 1026-beforeAround || back[len(back)-1].Time != 1299 {
		t.Fatal(back[0].Time, back[len(back)-1].Time)
	}
}

func TestLinesInAndOut(t *testing.T) {
	var written bytes.Buffer
	in := strings.NewReader("nonsense\n" + `{"cmd":"start"}` + "\n" + `{"cmd":"close"}` + "\n")
	if err := run(context.Background(), t.TempDir(), in, &out{writer: &written}); err != nil {
		t.Fatal(err)
	}
	var event map[string]any
	if err := json.Unmarshal(written.Bytes(), &event); err != nil {
		t.Fatal(err, written.String())
	}
	if event["event"] != "state" || event["state"] != "unlinked" {
		t.Fatal(written.String())
	}
}

func TestThePictureForLinking(t *testing.T) {
	address, err := picture("2@example,key,key")
	if err != nil || !strings.HasPrefix(address, "data:image/png;base64,iVBOR") {
		t.Fatal(address, err)
	}
}

// A JPEG as far as this program looks.
var jpeg = append([]byte{0xff, 0xd8, 0xff}, "picture"...)

func picturedMessage(caption string) *waE2E.Message {
	sum := sha256.Sum256(jpeg)
	return &waE2E.Message{ImageMessage: &waE2E.ImageMessage{
		Caption: proto.String(caption), Mimetype: proto.String("image/jpeg"), FileSHA256: sum[:],
		FileLength: proto.Uint64(uint64(len(jpeg))), Width: proto.Uint32(40), Height: proto.Uint32(30),
		JPEGThumbnail: jpeg,
	}}
}

func (r *recorded) last(kind string) map[string]any {
	r.mu.Lock()
	defer r.mu.Unlock()
	for i := len(r.list) - 1; i >= 0; i-- {
		if r.list[i]["event"] == kind {
			return r.list[i]
		}
	}
	return nil
}

func shownMessage(s *session, chat types.JID, at int) message {
	msg := s.messages.history(chat.String(), "")[at]
	s.show(&msg)
	return msg
}

func TestPictures(t *testing.T) {
	s, seen := testSession(t)
	s.handle(incoming(anna, anna, "P1", picturedMessage("The dog")))

	msg := shownMessage(s, anna, 0)
	if msg.Kind != "image" || msg.Caption != "The dog" || msg.Width != 40 || msg.Height != 30 ||
		!strings.HasPrefix(msg.Thumb, "data:image/jpeg;base64,") || msg.File != "" ||
		msg.Text != "[Photo] The dog" {
		t.Fatalf("%+v", msg)
	}

	// Not linked, so it cannot be fetched.
	s.fetch(anna.String(), "P1")
	if event := seen.last("media"); event["failed"] != true {
		t.Fatal(event)
	}
	// As if it had been.
	name := msg.attachment.file
	if err := s.keep(name, jpeg); err != nil {
		t.Fatal(err)
	}
	s.fetch(anna.String(), "P1")
	if event := seen.last("media"); event["file"] != s.mediaPath(name) || event["id"] != "P1" {
		t.Fatal(event)
	}
	s.prune()
	if !exists(s.mediaPath(name)) {
		t.Fatal("removed while in use")
	}

	// Taken back: neither the message nor the file shows it any more.
	s.handle(incoming(anna, anna, "P2", &waE2E.Message{ProtocolMessage: &waE2E.ProtocolMessage{
		Type: waE2E.ProtocolMessage_REVOKE.Enum(),
		Key:  &waCommon.MessageKey{ID: proto.String("P1"), FromMe: proto.Bool(true)}}}))
	msg = shownMessage(s, anna, 0)
	if msg.Text != "[Deleted]" || msg.Kind != "" || msg.Thumb != "" || exists(s.mediaPath(name)) {
		t.Fatalf("%+v", msg)
	}
}

func TestGifsButNotFilmsOrViewOnce(t *testing.T) {
	s, _ := testSession(t)
	sum := sha256.Sum256([]byte("moving"))
	video := func(gif bool) *waE2E.Message {
		return &waE2E.Message{VideoMessage: &waE2E.VideoMessage{Mimetype: proto.String("video/mp4"),
			FileSHA256: sum[:], GifPlayback: proto.Bool(gif)}}
	}
	s.handle(incoming(anna, anna, "V1", video(true)))
	s.handle(incoming(anna, anna, "V2", video(false)))
	once := incoming(anna, anna, "V3", picturedMessage(""))
	once.IsViewOnce = true
	s.handle(once)

	gif, film, secret := shownMessage(s, anna, 0), shownMessage(s, anna, 1), shownMessage(s, anna, 2)
	if gif.Kind != "gif" || gif.Text != "[GIF]" {
		t.Fatalf("%+v", gif)
	}
	if film.Kind != "" || film.Text != "[Video]" {
		t.Fatalf("%+v", film)
	}
	if secret.Kind != "" || secret.Thumb != "" || secret.attachment.media != nil {
		t.Fatalf("%+v", secret)
	}
}

func TestAPictureThatDoesNotGetAway(t *testing.T) {
	s, seen := testSession(t)
	ready := filepath.Join(t.TempDir(), "ready.jpg")
	if err := os.WriteFile(ready, jpeg, 0o600); err != nil {
		t.Fatal(err)
	}
	s.sendPicture(anna.String(), ready, base64.StdEncoding.EncodeToString(jpeg), 40, 30, "Look")
	if exists(ready) {
		t.Fatal("left behind")
	}
	msg := shownMessage(s, anna, 0)
	if !msg.Mine || msg.Kind != "image" || msg.Caption != "Look" || !exists(msg.File) {
		t.Fatalf("%+v", msg)
	}
	// There is no connection here.
	for tries := 0; shownMessage(s, anna, 0).Text != "[Not sent] [Photo] Look"; tries++ {
		if tries > 100 {
			t.Fatal(shownMessage(s, anna, 0).Text)
		}
		time.Sleep(50 * time.Millisecond)
	}
	if seen.last("error") == nil {
		t.Fatal("not told")
	}
}

func TestMessagesFromAnEarlierVersion(t *testing.T) {
	path := filepath.Join(t.TempDir(), "messages.db")
	db, err := openDatabase(path)
	if err != nil {
		t.Fatal(err)
	}
	_, err = db.Exec(`CREATE TABLE messages (chat TEXT NOT NULL, id TEXT NOT NULL,
		sender TEXT NOT NULL DEFAULT '', mine INTEGER NOT NULL, text TEXT NOT NULL,
		time INTEGER NOT NULL, expires INTEGER NOT NULL DEFAULT 0,
		unread INTEGER NOT NULL DEFAULT 0, PRIMARY KEY (chat, id));
		INSERT INTO messages (chat, id, mine, text, time) VALUES ('a', '1', 0, '[Photo]', 5);`)
	db.Close()
	if err != nil {
		t.Fatal(err)
	}
	for range 2 { // And once it is up to date.
		kept, err := openMessages(path)
		if err != nil {
			t.Fatal(err)
		}
		old := kept.history("a", "")
		kept.close()
		if len(old) != 1 || old[0].Text != "[Photo]" || old[0].Kind != "" {
			t.Fatalf("%+v", old)
		}
	}
}
