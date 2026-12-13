package main

import (
	"database/sql"
	"net/url"
	"strings"

	_ "modernc.org/sqlite" // SQLite written in Go, so that no C is needed.
)

// openDatabase opens or creates an SQLite file. More pragmas may be added.
func openDatabase(path string, pragmas ...string) (*sql.DB, error) {
	query := "_pragma=foreign_keys(1)&_pragma=busy_timeout(10000)" +
		"&_pragma=journal_mode(WAL)&_pragma=secure_delete(1)"
	for _, pragma := range pragmas {
		query += "&_pragma=" + pragma
	}
	address := url.URL{Scheme: "file", Path: path, RawQuery: query}
	return sql.Open("sqlite", address.String())
}

// messages keeps the chats and their messages. WhatsApp's servers do not keep
// them for a linked device, so they have to be kept here.
type messages struct{ db *sql.DB }

type chat struct {
	ID     string `json:"id"`
	Name   string `json:"name"`
	Last   string `json:"last"`
	Time   int64  `json:"time"`
	Unread int    `json:"unread"`
	Muted  bool   `json:"muted"`
}

type message struct {
	ID   string `json:"id"`
	Name string `json:"name"` // Who wrote it, in a group.
	Text string `json:"text"`
	Time int64  `json:"time"`
	Mine bool   `json:"mine"`
	// For a picture or GIF, filled in when it is to be shown.
	Kind    string `json:"kind,omitempty"`
	Caption string `json:"caption,omitempty"`
	Thumb   string `json:"thumb,omitempty"`
	File    string `json:"file,omitempty"`
	Width   uint32 `json:"width,omitempty"`
	Height  uint32 `json:"height,omitempty"`

	sender     string
	expires    int64
	unread     bool
	attachment attachment
}

// How many chats are listed, and how many messages of one are shown at first.
const (
	listedChats   = 200
	shownMessages = 100
	beforeAround  = 20
	mostMessages  = 400
)

func openMessages(path string) (*messages, error) {
	// The history comes as thousands of messages; waiting for the disk after
	// each would take long on an old computer.
	db, err := openDatabase(path, "synchronous(NORMAL)")
	if err != nil {
		return nil, err
	}
	db.SetMaxOpenConns(1)
	_, err = db.Exec(`
		CREATE TABLE IF NOT EXISTS chats (
			id TEXT PRIMARY KEY, name TEXT NOT NULL DEFAULT '', time INTEGER NOT NULL DEFAULT 0,
			unread INTEGER NOT NULL DEFAULT 0, muted INTEGER NOT NULL DEFAULT 0,
			expiry INTEGER NOT NULL DEFAULT 0);
		CREATE TABLE IF NOT EXISTS messages (
			chat TEXT NOT NULL, id TEXT NOT NULL, sender TEXT NOT NULL DEFAULT '',
			mine INTEGER NOT NULL, text TEXT NOT NULL, time INTEGER NOT NULL,
			expires INTEGER NOT NULL DEFAULT 0, unread INTEGER NOT NULL DEFAULT 0,
			PRIMARY KEY (chat, id));
		CREATE INDEX IF NOT EXISTS by_time ON messages (chat, time);`)
	if err == nil {
		err = addColumns(db)
	}
	if err != nil {
		db.Close()
		return nil, err
	}
	return &messages{db}, nil
}

// addColumns brings what an earlier version stored up to date.
func addColumns(db *sql.DB) error {
	for _, column := range []string{"kind TEXT NOT NULL DEFAULT ''",
		"file TEXT NOT NULL DEFAULT ''", "media BLOB", "thumb BLOB"} {
		name, _, _ := strings.Cut(column, " ")
		var there int
		if err := db.QueryRow(`SELECT count(*) FROM pragma_table_info('messages') WHERE name = ?`,
			name).Scan(&there); err != nil {
			return err
		}
		if there == 0 {
			if _, err := db.Exec(`ALTER TABLE messages ADD COLUMN ` + column); err != nil {
				return err
			}
		}
	}
	return nil
}

func (m *messages) close() { m.db.Close() }

func (m *messages) clear() {
	m.db.Exec(`DELETE FROM messages; DELETE FROM chats;`)
}

// touch makes sure the chat is there, and moves it up if this is newer.
func (m *messages) touch(chat string, time int64) {
	m.db.Exec(`INSERT INTO chats (id, time) VALUES (?1, ?2)
		ON CONFLICT (id) DO UPDATE SET time = max(time, ?2)`, chat, time)
}

func (m *messages) setName(chat, name string) {
	if name != "" {
		m.touch(chat, 0)
		m.db.Exec(`UPDATE chats SET name = ? WHERE id = ?`, name, chat)
	}
}

func (m *messages) name(chat string) (name string) {
	m.db.QueryRow(`SELECT name FROM chats WHERE id = ?`, chat).Scan(&name)
	return
}

// setMuted takes the time until which it is quiet, or -1 for good.
func (m *messages) setMuted(chat string, until int64) {
	m.touch(chat, 0)
	m.db.Exec(`UPDATE chats SET muted = ? WHERE id = ?`, until, chat)
}

// setExpiry says after how many seconds new messages of a chat disappear.
func (m *messages) setExpiry(chat string, seconds int64) {
	m.touch(chat, 0)
	m.db.Exec(`UPDATE chats SET expiry = ? WHERE id = ?`, seconds, chat)
}

func (m *messages) expiry(chat string) (seconds int64) {
	m.db.QueryRow(`SELECT expiry FROM chats WHERE id = ?`, chat).Scan(&seconds)
	return
}

// add stores a message. False if it was there already.
func (m *messages) add(chat string, msg message) bool {
	result, err := m.db.Exec(`INSERT OR IGNORE INTO messages
		(chat, id, sender, mine, text, time, expires, unread, kind, file, media, thumb)
		VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)`,
		chat, msg.ID, msg.sender, msg.Mine, msg.Text, msg.Time, msg.expires, msg.unread,
		msg.attachment.kind, msg.attachment.file, msg.attachment.media, msg.attachment.thumb)
	if err != nil {
		return false
	}
	added, _ := result.RowsAffected()
	m.touch(chat, msg.Time)
	return added > 0
}

// edit changes the words of a message, if it is from the one said to have. A new
// text under a picture comes with what is needed to show it.
func (m *messages) edit(chat, id, sender string, mine bool, text string, now attachment) {
	result, err := m.db.Exec(`UPDATE messages SET text = ? WHERE chat = ? AND id = ? AND mine = ?
		AND (mine OR sender = ?)`, text, chat, id, mine, sender)
	if err != nil || now.kind == "" {
		return
	}
	if changed, _ := result.RowsAffected(); changed > 0 {
		m.db.Exec(`UPDATE messages SET media = ? WHERE chat = ? AND id = ? AND kind = ?
			AND file = ?`, now.media, chat, id, now.kind, now.file)
	}
}

// remove empties a message that its writer, or an admin, has taken back. With a
// sender, only if it is theirs.
func (m *messages) remove(chat, id, sender string, mine, anyone bool) {
	m.db.Exec(`UPDATE messages SET text = '[Deleted]', kind = '', file = '', media = NULL,
		thumb = NULL WHERE chat = ? AND id = ? AND (? OR (mine = ? AND (mine OR sender = ?)))`,
		chat, id, anyone, mine, sender)
}

// attachment gives the file of a message and what is needed to fetch it.
func (m *messages) attachment(chat, id string) (file string, media []byte) {
	m.db.QueryRow(`SELECT file, media FROM messages WHERE chat = ? AND id = ?`, chat, id).
		Scan(&file, &media)
	return
}

// files are the names that some message still has use for.
func (m *messages) files() (map[string]bool, error) {
	rows, err := m.db.Query(`SELECT DISTINCT file FROM messages WHERE file != ''`)
	if err != nil {
		return nil, err
	}
	defer rows.Close()
	result := map[string]bool{}
	for rows.Next() {
		var name string
		if err := rows.Scan(&name); err != nil {
			return nil, err
		}
		result[name] = true
	}
	return result, rows.Err()
}

func (m *messages) setText(chat, id, text string) {
	m.db.Exec(`UPDATE messages SET text = ? WHERE chat = ? AND id = ?`, text, chat, id)
}

func (m *messages) delete(chat, id string) {
	m.db.Exec(`DELETE FROM messages WHERE chat = ? AND id = ?`, chat, id)
}

func (m *messages) deleteChat(chat string) {
	m.db.Exec(`DELETE FROM messages WHERE chat = ?`, chat)
	m.db.Exec(`DELETE FROM chats WHERE id = ?`, chat)
}

func (m *messages) setUnread(chat string, count int) {
	m.db.Exec(`UPDATE chats SET unread = ? WHERE id = ?`, count, chat)
	if count == 0 {
		m.db.Exec(`UPDATE messages SET unread = 0 WHERE chat = ?`, chat)
	}
}

func (m *messages) countUnread(chat string) {
	m.db.Exec(`UPDATE chats SET unread = unread + 1 WHERE id = ?`, chat)
}

// markNewest marks the newest messages from others as unread, so that they can
// be answered with a read receipt later.
func (m *messages) markNewest(chat string, count int) {
	m.db.Exec(`UPDATE messages SET unread = 1 WHERE chat = ?1 AND id IN
		(SELECT id FROM messages WHERE chat = ?1 AND NOT mine ORDER BY time DESC LIMIT ?2)`,
		chat, count)
}

// unread gives the unread messages of a chat, by who wrote them.
func (m *messages) unread(chat string) map[string][]string {
	result := map[string][]string{}
	rows, err := m.db.Query(`SELECT sender, id FROM messages WHERE chat = ? AND unread`, chat)
	if err != nil {
		return result
	}
	defer rows.Close()
	for rows.Next() {
		var sender, id string
		if rows.Scan(&sender, &id) == nil {
			result[sender] = append(result[sender], id)
		}
	}
	return result
}

// purge removes the messages whose time to disappear has come.
func (m *messages) purge(now int64) (removed bool) {
	result, err := m.db.Exec(`DELETE FROM messages WHERE expires > 0 AND expires <= ?`, now)
	if err != nil {
		return false
	}
	count, _ := result.RowsAffected()
	return count > 0
}

// chats lists the chats, the newest first. The names may still be empty.
func (m *messages) chats(now int64) []chat {
	rows, err := m.db.Query(`SELECT c.id, c.name, c.time, c.unread,
		c.muted = -1 OR c.muted > ?,
		coalesce((SELECT text FROM messages WHERE chat = c.id ORDER BY time DESC LIMIT 1), '')
		FROM chats c WHERE c.time > 0 ORDER BY c.time DESC LIMIT ?`, now, listedChats)
	if err != nil {
		return nil
	}
	defer rows.Close()
	result := []chat{}
	for rows.Next() {
		var c chat
		if rows.Scan(&c.ID, &c.Name, &c.Time, &c.Unread, &c.Muted, &c.Last) == nil {
			if runes := []rune(c.Last); len(runes) > 120 {
				c.Last = string(runes[:120])
			}
			result = append(result, c)
		}
	}
	return result
}

// history gives the newest messages of a chat in the order they were written.
// With "around", it reaches back to a little before that message.
func (m *messages) history(chat, around string) []message {
	from := int64(0)
	limit := shownMessages
	if around != "" {
		var at int64
		if m.db.QueryRow(`SELECT time FROM messages WHERE chat = ? AND id = ?`, chat, around).
			Scan(&at) == nil {
			limit = mostMessages
			from = at
			m.db.QueryRow(`SELECT coalesce(min(time), ?3) FROM (SELECT time FROM messages
				WHERE chat = ?1 AND time < ?3 ORDER BY time DESC LIMIT ?2)`,
				chat, beforeAround, at).Scan(&from)
		}
	}
	// From "around" the oldest are kept if there are too many, else the newest.
	order := "DESC"
	if from > 0 {
		order = "ASC"
	}
	rows, err := m.db.Query(`SELECT id, sender, mine, text, time, kind, file, media, thumb
		FROM messages
		WHERE chat = ? AND time >= ? ORDER BY time `+order+`, rowid `+order+` LIMIT ?`,
		chat, from, limit)
	if err != nil {
		return nil
	}
	defer rows.Close()
	result := []message{}
	for rows.Next() {
		var msg message
		a := &msg.attachment
		if rows.Scan(&msg.ID, &msg.sender, &msg.Mine, &msg.Text, &msg.Time,
			&a.kind, &a.file, &a.media, &a.thumb) == nil {
			msg.Kind = a.kind
			result = append(result, msg)
		}
	}
	if order == "DESC" {
		for i, j := 0, len(result)-1; i < j; i, j = i+1, j-1 {
			result[i], result[j] = result[j], result[i]
		}
	}
	return result
}

// move puts what is stored under one address under another, when it turns out
// that both are the same person.
func (m *messages) move(from, to string) {
	m.db.Exec(`INSERT INTO chats (id, name, time, unread, muted, expiry)
		SELECT ?2, name, time, unread, muted, expiry FROM chats WHERE id = ?1
		ON CONFLICT (id) DO UPDATE SET time = max(time, excluded.time),
		unread = unread + excluded.unread`, from, to)
	m.db.Exec(`UPDATE OR IGNORE messages SET chat = ?2 WHERE chat = ?1`, from, to)
	m.deleteChat(from)
}
