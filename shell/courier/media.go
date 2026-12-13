package main

// Pictures and GIFs. What is needed to fetch one is kept with its message; the
// file itself is fetched when it is to be seen, into the folder "media".

import (
	"bytes"
	"context"
	"encoding/base64"
	"encoding/hex"
	"os"
	"path/filepath"
	"sort"
	"strings"
	"time"

	"go.mau.fi/whatsmeow"
	"go.mau.fi/whatsmeow/proto/waE2E"
	"google.golang.org/protobuf/proto"
)

const (
	// Larger files are left to the phone.
	largestFile = 25 << 20
	// The oldest files are removed when the folder grows past this.
	mostKept = 300 << 20
)

var extensions = map[string]string{
	"image/jpeg": ".jpg", "image/png": ".png", "image/webp": ".webp", "video/mp4": ".mp4",
}

// attachment is the picture or GIF of a message.
type attachment struct {
	kind  string // "image", "gif" or empty.
	file  string // The name it gets here: what it holds, so never twice.
	media []byte // What is needed to fetch it.
	thumb []byte // A small preview that came with the message.
}

func fileName(sum []byte, mimetype string) string {
	extension := extensions[mimetype]
	if len(sum) != 32 || extension == "" {
		return ""
	}
	return hex.EncodeToString(sum) + extension
}

// attached gives what can be shown of a message. Quotes and previews are not
// kept among what is needed to fetch it.
func attached(m *waE2E.Message) attachment {
	var a attachment
	var needed *waE2E.Message
	if image := m.GetImageMessage(); image != nil {
		a.kind = "image"
		a.file = fileName(image.GetFileSHA256(), image.GetMimetype())
		a.thumb = image.GetJPEGThumbnail()
		copied := proto.Clone(image).(*waE2E.ImageMessage)
		copied.JPEGThumbnail, copied.ContextInfo = nil, nil
		needed = &waE2E.Message{ImageMessage: copied}
	} else if video := m.GetVideoMessage(); video.GetGifPlayback() {
		a.kind = "gif"
		a.file = fileName(video.GetFileSHA256(), video.GetMimetype())
		a.thumb = video.GetJPEGThumbnail()
		copied := proto.Clone(video).(*waE2E.VideoMessage)
		copied.JPEGThumbnail, copied.ContextInfo = nil, nil
		needed = &waE2E.Message{VideoMessage: copied}
	}
	if a.file == "" {
		return attachment{}
	}
	var err error
	if a.media, err = proto.Marshal(needed); err != nil {
		return attachment{}
	}
	return a
}

// show fills in what the screen needs to know about an attachment.
func (s *session) show(msg *message) {
	if msg.Kind == "" {
		return
	}
	needed := &waE2E.Message{}
	if proto.Unmarshal(msg.attachment.media, needed) != nil {
		msg.Kind = ""
		return
	}
	if image := needed.GetImageMessage(); image != nil {
		msg.Caption = image.GetCaption()
		msg.Width, msg.Height = image.GetWidth(), image.GetHeight()
	} else {
		video := needed.GetVideoMessage()
		msg.Caption = video.GetCaption()
		msg.Width, msg.Height = video.GetWidth(), video.GetHeight()
	}
	if bytes.HasPrefix(msg.attachment.thumb, []byte{0xff, 0xd8}) {
		msg.Thumb = "data:image/jpeg;base64," + base64.StdEncoding.EncodeToString(msg.attachment.thumb)
	}
	if path := s.mediaPath(msg.attachment.file); exists(path) {
		msg.File = path
	}
}

func (s *session) mediaPath(name string) string {
	return filepath.Join(s.folder, "media", filepath.Base(name))
}

func exists(path string) bool {
	_, err := os.Stat(path)
	return err == nil
}

// keep writes a file in the folder for media, whole or not at all.
func (s *session) keep(name string, data []byte) error {
	path := s.mediaPath(name)
	if err := os.MkdirAll(filepath.Dir(path), 0o700); err != nil {
		return err
	}
	if err := os.WriteFile(path+".part", data, 0o600); err != nil {
		return err
	}
	return os.Rename(path+".part", path)
}

// fetch brings the file of a message here, and tells where it is.
func (s *session) fetch(chat, id string) {
	answer := func(file string) {
		event := map[string]any{"event": "media", "chat": chat, "id": id}
		if file == "" {
			event["failed"] = true
		} else {
			event["file"] = file
		}
		s.emit(event)
	}
	name, media := s.messages.attachment(chat, id)
	needed := &waE2E.Message{}
	if name == "" || proto.Unmarshal(media, needed) != nil {
		answer("")
		return
	}
	path := s.mediaPath(name)
	if exists(path) {
		answer(path)
		return
	}
	var source whatsmeow.DownloadableMessage
	var size uint64
	if image := needed.GetImageMessage(); image != nil {
		source, size = image, image.GetFileLength()
	} else {
		source, size = needed.GetVideoMessage(), needed.GetVideoMessage().GetFileLength()
	}
	client := s.current()
	if size > largestFile || !client.IsLoggedIn() {
		answer("")
		return
	}
	s.mu.Lock()
	busy := s.fetching[id]
	s.fetching[id] = true
	s.mu.Unlock()
	if busy {
		return
	}
	go func() {
		defer func() {
			s.mu.Lock()
			delete(s.fetching, id)
			s.mu.Unlock()
		}()
		ctx, cancel := context.WithTimeout(s.ctx, 2*time.Minute)
		defer cancel()
		// Checked against what the message says the file holds.
		data, err := client.Download(ctx, source)
		if err != nil || len(data) > largestFile || s.keep(name, data) != nil {
			answer("")
			return
		}
		answer(path)
	}()
}

// prune removes the files of messages that are gone, and the oldest ones if
// there are too many.
func (s *session) prune() {
	folder := filepath.Join(s.folder, "media")
	entries, err := os.ReadDir(folder)
	if err != nil {
		return
	}
	wanted, err := s.messages.files()
	if err != nil {
		return
	}
	var kept []os.FileInfo
	total := int64(0)
	for _, entry := range entries {
		info, err := entry.Info()
		if err != nil {
			continue
		}
		// One that is being written is left alone.
		if strings.HasSuffix(entry.Name(), ".part") && time.Since(info.ModTime()) < time.Hour {
			continue
		}
		if !wanted[entry.Name()] {
			os.Remove(filepath.Join(folder, entry.Name()))
			continue
		}
		kept = append(kept, info)
		total += info.Size()
	}
	sort.Slice(kept, func(i, j int) bool { return kept[i].ModTime().Before(kept[j].ModTime()) })
	for _, info := range kept {
		if total <= mostKept {
			break
		}
		os.Remove(filepath.Join(folder, info.Name()))
		total -= info.Size()
	}
}

// sendPicture sends a JPEG that Albatross has made ready, and removes it from
// where it was left.
func (s *session) sendPicture(chat, path, thumb string, width, height uint32, caption string) {
	data, err := os.ReadFile(path)
	if err != nil || !bytes.HasPrefix(data, []byte{0xff, 0xd8}) || len(data) > largestFile {
		s.fail("The picture could not be read.")
		return
	}
	preview, _ := base64.StdEncoding.DecodeString(thumb)
	s.sendMedia(chat, data, preview, width, height, caption)
	os.Remove(path)
}
