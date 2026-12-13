// albatross-courier speaks WhatsApp for Albatross, as a linked device of the
// user's phone. Albatross starts it and talks with it over standard input and
// output, one JSON object per line. The protocol is described in src/courier.h.
//
// It opens no port, and connects to nothing but WhatsApp.
package main

import (
	"bufio"
	"context"
	"encoding/json"
	"flag"
	"fmt"
	"io"
	"os"
	"sync"
	"syscall"
)

// command is what Albatross asks for.
type command struct {
	Cmd    string `json:"cmd"`
	Chat   string `json:"chat"`
	Around string `json:"around"`
	Text   string `json:"text"`
	ID     string `json:"id"`
	Path   string `json:"path"`
	Thumb  string `json:"thumb"`
	Width  uint32 `json:"width"`
	Height uint32 `json:"height"`
}

// out writes events, one at a time.
type out struct {
	mu     sync.Mutex
	writer io.Writer
}

func (o *out) emit(event map[string]any) {
	line, err := json.Marshal(event)
	if err != nil {
		return
	}
	o.mu.Lock()
	defer o.mu.Unlock()
	o.writer.Write(append(line, '\n'))
}

func run(ctx context.Context, store string, in io.Reader, events *out) error {
	session, err := newSession(ctx, store, events.emit)
	if err != nil {
		return err
	}
	defer session.close()

	lines := bufio.NewScanner(in)
	lines.Buffer(make([]byte, 64*1024), 1024*1024)
	// Ends when Albatross closes the pipe.
	for lines.Scan() {
		var c command
		if json.Unmarshal(lines.Bytes(), &c) != nil {
			continue
		}
		switch c.Cmd {
		case "start":
			session.start()
		case "link":
			session.link()
		case "unlink":
			session.unlink()
		case "stop":
			session.stop()
		case "open":
			session.open(c.Chat, c.Around)
		case "close":
			session.closeChat()
		case "send":
			session.send(c.Chat, c.Text)
		case "fetch":
			session.fetch(c.Chat, c.ID)
		case "sendPicture":
			session.sendPicture(c.Chat, c.Path, c.Thumb, c.Width, c.Height, c.Text)
		}
	}
	return lines.Err()
}

func main() {
	store := flag.String("store", "", "folder for the keys and messages")
	flag.Parse()
	if *store == "" {
		fmt.Fprintln(os.Stderr, "albatross-courier: --store is needed")
		os.Exit(2)
	}
	// What is written here is for the user alone.
	syscall.Umask(0o077)
	events := &out{writer: os.Stdout}
	if err := run(context.Background(), *store, os.Stdin, events); err != nil {
		events.emit(map[string]any{"event": "error", "text": "WhatsApp could not be started."})
		fmt.Fprintln(os.Stderr, "albatross-courier:", err)
		os.Exit(1)
	}
}
