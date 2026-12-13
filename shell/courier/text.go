package main

import (
	"strings"

	"go.mau.fi/whatsmeow/proto/waE2E"
)

// words says what a message is, in text. Albatross shows no pictures or sound;
// those are looked at on the phone. Empty for what is not to be listed, such
// as reactions.
func words(m *waE2E.Message) string {
	with := func(kind, caption string) string {
		return strings.TrimSpace(kind + " " + caption)
	}
	switch {
	case m == nil:
		return ""
	case m.GetConversation() != "":
		return m.GetConversation()
	case m.GetExtendedTextMessage() != nil:
		return m.GetExtendedTextMessage().GetText()
	case m.GetImageMessage() != nil:
		return with("[Photo]", m.GetImageMessage().GetCaption())
	case m.GetVideoMessage().GetGifPlayback():
		return with("[GIF]", m.GetVideoMessage().GetCaption())
	case m.GetVideoMessage() != nil:
		return with("[Video]", m.GetVideoMessage().GetCaption())
	case m.GetPtvMessage() != nil:
		return "[Video message]"
	case m.GetAudioMessage() != nil:
		if m.GetAudioMessage().GetPTT() {
			return "[Voice message]"
		}
		return "[Audio]"
	case m.GetDocumentMessage() != nil:
		return with(with("[File]", m.GetDocumentMessage().GetFileName()),
			m.GetDocumentMessage().GetCaption())
	case m.GetStickerMessage() != nil:
		return "[Sticker]"
	case m.GetLocationMessage() != nil, m.GetLiveLocationMessage() != nil:
		return "[Location]"
	case m.GetContactMessage() != nil:
		return with("[Contact]", m.GetContactMessage().GetDisplayName())
	case m.GetContactsArrayMessage() != nil:
		return "[Contacts]"
	case m.GetPollCreationMessage() != nil:
		return with("[Poll]", m.GetPollCreationMessage().GetName())
	case m.GetPollCreationMessageV2() != nil:
		return with("[Poll]", m.GetPollCreationMessageV2().GetName())
	case m.GetPollCreationMessageV3() != nil:
		return with("[Poll]", m.GetPollCreationMessageV3().GetName())
	case m.GetGroupInviteMessage() != nil:
		return "[Group invitation, open on your phone]"
	case m.GetTemplateMessage() != nil, m.GetInteractiveMessage() != nil,
		m.GetButtonsMessage() != nil, m.GetListMessage() != nil:
		return "[Message, open on your phone]"
	}
	return ""
}

// lifetime is how many seconds a disappearing message stays, or 0.
func lifetime(m *waE2E.Message) int64 {
	for _, context := range []*waE2E.ContextInfo{
		m.GetExtendedTextMessage().GetContextInfo(),
		m.GetImageMessage().GetContextInfo(),
		m.GetVideoMessage().GetContextInfo(),
		m.GetAudioMessage().GetContextInfo(),
		m.GetDocumentMessage().GetContextInfo(),
		m.GetStickerMessage().GetContextInfo(),
		m.GetLocationMessage().GetContextInfo(),
		m.GetContactMessage().GetContextInfo(),
	} {
		if context.GetExpiration() > 0 {
			return int64(context.GetExpiration())
		}
	}
	return 0
}
