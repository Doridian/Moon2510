package hub

import (
	"context"
	"encoding/binary"
	"errors"
	"fmt"
	"io"
	"sync"
	"sync/atomic"
	"time"
)

// What happened, as port/net/link.h numbers it (LINK_*).
const (
	Nothing = 0
	Message = 1
	Came    = 2
	Gone    = 3
	Data    = 4
	HostNow = 5
	Chat    = 6
	Sent    = 7
	Lost    = 8
	Invite  = 9

	newDescription = -1 // not told: it takes its place among the others
)

// An Event is one thing that happened; link.h says what its fields are for each kind.
type Event struct {
	Kind   int
	Player int
	Value  int
	Bytes  []byte
}

const (
	// What waits for the program to take it. Beyond this the stream isn't read on
	eventBytesMost = 16 << 20
	eventsMost     = 1 << 16
	// Of that, messages that may be lost. Beyond this they are
	looseEventsMost     = 4096
	looseEventBytesMost = 4 << 20
	// This program's own datagrams that wait to be sent
	datagramsMost = 256
	// The messages are held up when so much waits, or one for so long
	heldUpBytes = 64 << 10
	heldUpTime  = 250 * time.Millisecond
	// Longer messages needn't be tried as datagrams: no usual network has these
	datagramSizeMost = 9000
)

// A Client is one program's place in a session. Its methods don't wait.
type Client struct {
	conn      connection
	stream    *queue
	datagrams *queue
	control   *queue // what the host says while the stream is held up

	mu         sync.Mutex
	taken      sync.Cond // events were, or there won't be any more
	events     []Event
	bytes      int
	loose      int
	looseBytes int
	present    map[int]bool // who's in the session, as of what has come

	// As of the last event given
	own, host   int
	data        map[int][]byte // of all in the session
	description []byte

	last      int               // the last message's number
	described int               // and the last description's
	unsent    map[int]*outgoing // the sure messages without a Sent yet
	over      bool              // nothing more comes: Lost is the last
	gone      bool              // Lost was given
	closed    bool
}

var refusals = map[byte]string{
	refusedVersion: "the host has another version of the program than you: all need the same one",
	refusedKey:     "the invite isn't for this session (any more)",
	refusedFull:    "the session is full, or over",
	refusedAddress: "too many players have joined from this address already",
}

func refusal(why byte) error {
	if text := refusals[why]; text != "" {
		return errors.New(text)
	}
	return errors.New("the hub refuses")
}

func helloFrame(key [keySize]byte, wants byte, name string) []byte {
	frame := append(newFrame(saysHello, helloSize+len(name)), magic...)
	frame = append(binary.LittleEndian.AppendUint16(frame, Version), wants)
	return sealed(append(append(frame, key[:]...), name...))
}

func checkName(name string) error {
	if len(name) > NameMost || !goodText([]byte(name)) {
		return fmt.Errorf("the name isn't a text of at most %d bytes", NameMost)
	}
	return nil
}

// join says hello over a connection and waits for the welcome, or until ctx is over.
func join(ctx context.Context, c connection, key [keySize]byte, name string) (*Client, error) {
	if err := checkName(name); err != nil {
		c.Close()
		return nil, err
	}
	p := &Client{conn: c, stream: newQueue(), datagrams: newQueue(), control: newQueue(), present: map[int]bool{}, data: map[int][]byte{},
		unsent: map[int]*outgoing{}}
	p.taken.L = &p.mu
	p.stream.push(&outgoing{bytes: helloFrame(key, wantsToJoin, name)})
	go writeStream(c, p.stream, new(atomic.Int64))
	defer context.AfterFunc(ctx, c.Close)()
	for p.own == 0 {
		kind, body, err := readFrame(c, mostOfHubs)
		if err == nil && kind == tellsRefused && len(body) == 1 {
			c.Close()
			return nil, refusal(body[0])
		}
		switch {
		case err != nil:
		case kind == tellsDescription:
			p.description = body
		case kind == tellsWelcome && len(body) == 8 && numberAt(body) > 0 && numberAt(body[4:]) > 0:
			p.own, p.host = numberAt(body), numberAt(body[4:])
		default:
			err = errNonsense
		}
		if err != nil {
			c.Close()
			return nil, fmt.Errorf("the hub's answer: %w", err)
		}
	}
	go writeDatagrams(c, p.datagrams, p.stream, func(datagram []byte) []byte {
		return p.messageFrame(p.number(), numberAt(datagram), 0, datagram[datagramHeaderSize:])
	})
	go writeControl(c, p.control)
	go p.receive()
	go p.receiveDatagrams()
	return p, nil
}

// askDescription is what the hub gives those who aren't in the session.
func askDescription(c connection, key [keySize]byte) ([]byte, error) {
	defer c.Close()
	if _, err := c.Write(helloFrame(key, wantsToKnowSession, "")); err != nil {
		return nil, err
	}
	kind, body, err := readFrame(c, mostOfHubs)
	switch {
	case err != nil:
		return nil, err
	case kind == tellsRefused && len(body) == 1:
		return nil, refusal(body[0])
	case kind != tellsDescription:
		return nil, errNonsense
	}
	return body, nil
}

func (p *Client) receive() {
	why := LostConnection
	for {
		kind, body, err := readFrame(p.conn, mostOfHubs)
		if err != nil {
			break
		}
		if kind == tellsOut && len(body) == 1 && (body[0] == LostPutOut || body[0] == LostEnded) {
			why = int(body[0])
			break
		}
		if !p.told(kind, body) {
			break
		}
	}
	p.mu.Lock()
	if !p.over {
		p.over = true
		p.add(Event{Kind: Lost, Value: why})
	}
	p.taken.Broadcast()
	p.mu.Unlock()
	p.stream.close()
	p.datagrams.close()
	p.control.close()
	p.conn.Close()
}

// writeControl writes the second stream, which is only opened when there's something for
// it.
func writeControl(c connection, control *queue) {
	var to io.Writer
	control.write(func(o *outgoing) (err error) {
		if to == nil {
			if to, err = c.OpenControl(c.Context()); err != nil {
				return err
			}
		}
		_, err = to.Write(o.bytes)
		return err
	})
}

// told adds what a frame of the hub's says to the events, when there's room. False: it
// makes no sense, or nobody wants it any more.
func (p *Client) told(kind byte, body []byte) bool {
	p.mu.Lock()
	defer p.mu.Unlock()
	for !p.closed && (p.bytes > eventBytesMost || len(p.events) > eventsMost) {
		p.taken.Wait()
	}
	if p.closed {
		return true
	}
	if kind == tellsDescription {
		p.add(Event{Kind: newDescription, Bytes: body})
		return true
	}
	if kind == tellsInvite {
		if _, err := parseInvite(string(body)); err != nil {
			return false
		}
		p.add(Event{Kind: Invite, Bytes: body})
		return true
	}
	if len(body) < 4 {
		return false
	}
	player, rest := numberAt(body), body[4:]
	if kind == tellsDone {
		if len(rest) != 1 {
			return false
		}
		number := player
		if _, known := p.unsent[number]; !known {
			return false
		}
		p.sent(number, rest[0] == 1)
		return true
	}
	if kind == tellsCame {
		if player < 1 || player == p.own || p.present[player] || len(p.present) >= PlayersMost || !goodText(rest) {
			return false
		}
		p.present[player] = true
		p.add(Event{Kind: Came, Player: player, Bytes: rest})
		return true
	}
	if !p.present[player] {
		return false
	}
	switch kind {
	case tellsGone:
		if len(rest) != 5 || rest[0] < GoneLeft || rest[0] > GoneLost {
			return false
		}
		host := numberAt(rest[1:])
		delete(p.present, player)
		if host != 0 && host != p.own && !p.present[host] {
			return false
		}
		p.add(Event{Kind: Gone, Player: player, Value: int(rest[0])})
		if host != 0 {
			p.add(Event{Kind: HostNow, Player: host})
		}
	case tellsData:
		p.add(Event{Kind: Data, Player: player, Bytes: rest})
	case tellsChat:
		if len(rest) == 0 || !goodText(rest) {
			return false
		}
		p.add(Event{Kind: Chat, Player: player, Bytes: rest})
	case tellsMessage:
		if len(rest) < 2 || rest[0] > 1 {
			return false
		}
		if rest[0] == 0 {
			p.addLoose(player, rest[1:])
		} else {
			p.add(Event{Kind: Message, Player: player, Value: 1, Bytes: rest[1:]})
		}
	default:
		return false
	}
	return true
}

func (p *Client) receiveDatagrams() {
	for {
		datagram, err := p.conn.ReceiveDatagram(p.conn.Context())
		if err != nil {
			return
		}
		if len(datagram) <= datagramHeaderSize || len(datagram) > datagramHeaderSize+MessageMost {
			continue
		}
		p.mu.Lock()
		if from := numberAt(datagram); p.present[from] && !p.over && !p.closed {
			p.addLoose(from, datagram[datagramHeaderSize:])
		}
		p.mu.Unlock()
	}
}

// add, addLoose and sent have the lock held.
func (p *Client) add(event Event) {
	p.events = append(p.events, event)
	p.bytes += len(event.Bytes)
}

func (p *Client) addLoose(player int, message []byte) {
	if p.loose < looseEventsMost && p.looseBytes+len(message) <= looseEventBytesMost {
		p.loose++
		p.looseBytes += len(message)
		p.add(Event{Kind: Message, Player: player, Bytes: message})
	}
}

func (p *Client) sent(number int, good bool) {
	delete(p.unsent, number)
	if !good {
		number = -number
	}
	p.add(Event{Kind: Sent, Value: number})
}

// Next takes the next thing that happened. `fits` is asked first for those the
// caller is told of: when it says no, the event stays, and is given all the same.
func (p *Client) Next(fits func(Event) bool) (event Event, taken bool) {
	p.mu.Lock()
	defer p.mu.Unlock()
	for !p.closed && len(p.events) > 0 {
		event = p.events[0]
		told := event.Kind != newDescription
		if told && !fits(event) {
			return event, false
		}
		p.events[0] = Event{}
		p.events = p.events[1:]
		p.bytes -= len(event.Bytes)
		p.taken.Signal()
		switch event.Kind {
		case newDescription:
			p.description = event.Bytes
		case Message:
			if event.Value == 0 {
				p.loose--
				p.looseBytes -= len(event.Bytes)
			}
		case Came:
			p.data[event.Player] = nil
		case Gone:
			delete(p.data, event.Player)
		case Data:
			p.data[event.Player] = event.Bytes
		case HostNow:
			p.host = event.Player
		case Lost:
			p.gone = true
		}
		if told {
			return event, true
		}
	}
	return Event{}, false
}

// Own is this player's number, Host the host's.
func (p *Client) Own() int {
	return p.own
}

func (p *Client) Host() int {
	p.mu.Lock()
	defer p.mu.Unlock()
	return p.host
}

// number is a new message's, newNumber the same with the lock held.
func (p *Client) number() int {
	p.mu.Lock()
	defer p.mu.Unlock()
	return p.newNumber()
}

func (p *Client) newNumber() int {
	p.last = p.last%(1<<31-1) + 1
	return p.last
}

func (p *Client) messageFrame(number, to int, sure byte, message []byte) []byte {
	frame := appendNumber(appendNumber(newFrame(saysMessage, 9+len(message)), number), to)
	return sealed(append(append(frame, sure), message...))
}

var (
	errOver    = errors.New("there's no session, or it's over")
	errNobody  = errors.New("there's no such player")
	errSize    = errors.New("the size is beyond the limits")
	errWaiting = errors.New("too much is waiting to be sent")
	errNotHost = errors.New("only the host may")
	errText    = errors.New("that's no UTF-8 text")
)

// open says what's wrong with saying something to a player now. With the lock held.
func (p *Client) open(to int) error {
	if p.closed || p.gone {
		return errOver
	}
	if to != All {
		if _, known := p.data[to]; !known || to == p.own {
			return errNobody
		}
	}
	return nil
}

// Send sends a message to a player or to All and gives its number.
func (p *Client) Send(to int, message []byte, sure bool) (int, error) {
	if len(message) < 1 || len(message) > MessageMost {
		return 0, errSize
	}
	p.mu.Lock()
	defer p.mu.Unlock()
	if err := p.open(to); err != nil {
		return 0, err
	}
	number := p.newNumber()
	if sure {
		if _, bytes := p.stream.waiting(); bytes+len(message) > WaitingMost {
			return 0, errWaiting
		}
		o := &outgoing{bytes: p.messageFrame(number, to, 1, message)}
		o.finished = func(bool) { o.bytes = nil }
		if !p.stream.push(o) {
			return 0, errOver
		}
		p.unsent[number] = o
		return number, nil
	}
	expires := time.Now().Add(looseTime)
	good := false
	if len(message) <= datagramSizeMost {
		datagram := append(appendNumber(make([]byte, 0, datagramHeaderSize+len(message)), to), message...)
		good = p.datagrams.pushLoose(&outgoing{bytes: datagram, expires: expires}, datagramsMost, looseBytesMost)
	} else {
		large := &outgoing{bytes: p.messageFrame(number, to, 0, message), expires: expires}
		good = p.stream.pushLoose(large, looseItemsMost, looseBytesMost)
	}
	if !good {
		return 0, errWaiting
	}
	return number, nil
}

// Cancel takes a sure message back if it hasn't left yet.
func (p *Client) Cancel(number int) bool {
	p.mu.Lock()
	defer p.mu.Unlock()
	o := p.unsent[number]
	if o == nil || p.over || !p.stream.remove(o) {
		return false
	}
	p.sent(number, false)
	return true
}

// Waiting is how many messages haven't left this program yet.
func (p *Client) Waiting() int {
	stream, _ := p.stream.waiting()
	datagrams, _ := p.datagrams.waiting()
	return stream + datagrams
}

// say sends a frame of the player's own. With the lock held.
func (p *Client) say(frame []byte) error {
	if _, bytes := p.stream.waiting(); bytes+len(frame) > WaitingMost+MessageMost {
		return errWaiting
	}
	if !p.stream.push(&outgoing{bytes: sealed(frame)}) {
		return errOver
	}
	return nil
}

// command sends what the host says of the session: in its place among the messages, but
// for when those are held up. Then it doesn't wait for them. With the lock held.
func (p *Client) command(frame []byte) error {
	_, bytes := p.stream.waiting()
	since, waits := p.stream.oldest()
	if bytes < heldUpBytes && (!waits || time.Since(since) < heldUpTime) {
		return p.say(frame)
	}
	if !p.control.push(&outgoing{bytes: sealed(frame)}) {
		return errOver
	}
	return nil
}

// Say sends a line of chat to a player or to All.
func (p *Client) Say(to int, text []byte) error {
	if len(text) < 1 || len(text) > ChatMost {
		return errSize
	}
	if !goodText(text) {
		return errText
	}
	p.mu.Lock()
	defer p.mu.Unlock()
	if err := p.open(to); err != nil {
		return err
	}
	return p.say(append(appendNumber(newFrame(saysChat, 4+len(text)), to), text...))
}

// SetData sets this player's data and tells the others.
func (p *Client) SetData(data []byte) error {
	if len(data) > DataMost {
		return errSize
	}
	p.mu.Lock()
	defer p.mu.Unlock()
	if err := p.open(All); err != nil {
		return err
	}
	if err := p.say(append(newFrame(saysData, len(data)), data...)); err != nil {
		return err
	}
	p.data[p.own] = append([]byte(nil), data...)
	return nil
}

// PlayerData is what a player has set, not to be changed.
func (p *Client) PlayerData(player int) []byte {
	p.mu.Lock()
	defer p.mu.Unlock()
	return p.data[player]
}

// PutOut puts a player out, for the host.
func (p *Client) PutOut(player int) error {
	p.mu.Lock()
	defer p.mu.Unlock()
	if err := p.open(player); err != nil {
		return err
	}
	if player == All {
		return errNobody
	}
	if p.host != p.own {
		return errNotHost
	}
	return p.command(appendNumber(newFrame(saysPutOut, 4), player))
}

// Describe sets the session's description, for the host.
func (p *Client) Describe(description []byte) error {
	if len(description) > DescriptionMost {
		return errSize
	}
	p.mu.Lock()
	defer p.mu.Unlock()
	if err := p.open(All); err != nil {
		return err
	}
	if p.host != p.own {
		return errNotHost
	}
	p.described++
	frame := appendNumber(newFrame(saysDescription, 4+len(description)), p.described)
	if err := p.command(append(frame, description...)); err != nil {
		return err
	}
	p.description = append([]byte(nil), description...)
	return nil
}

// Description is the session's, not to be changed.
func (p *Client) Description() []byte {
	p.mu.Lock()
	defer p.mu.Unlock()
	return p.description
}

// Close leaves the session. What was sent surely still goes, for a second at most: the
// channel is closed when that's over.
func (p *Client) Close() <-chan struct{} {
	p.mu.Lock()
	p.closed = true
	p.events, p.bytes = nil, 0
	p.taken.Broadcast()
	p.mu.Unlock()
	p.datagrams.close()
	p.control.end(nil)
	p.stream.end(&outgoing{bytes: sealed(newFrame(saysBye, 0))})
	left := make(chan struct{})
	go func() {
		linger(p.conn, p.stream)
		p.conn.Close()
		close(left)
	}()
	return left
}
