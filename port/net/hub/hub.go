package hub

import (
	"context"
	"crypto/rand"
	"crypto/subtle"
	"encoding/binary"
	"slices"
	"sync"
	"sync/atomic"
	"time"
)

// A Hub is one session: it numbers the players, passes their messages on and
// says who the host is. All it tells the players it tells them in one order.
type Hub struct {
	key [keySize]byte

	mu          sync.Mutex
	players     []*player // by their numbers, rising
	last        int       // the last number given
	host        int
	owner       int // the player whose going ends the hub, or 0
	description []byte
	ended       bool
	over        chan struct{} // closed when all have been told of the end
}

type player struct {
	number    int
	name      []byte
	data      []byte
	hasData   bool
	conn      connection
	stream    *queue
	datagrams *queue
	budget    *budget
}

// New makes a hub without players.
func New() *Hub {
	h := &Hub{over: make(chan struct{})}
	rand.Read(h.key[:]) // (never fails: it ends the program instead)
	return h
}

// Players is how many are in the session.
func (h *Hub) Players() int {
	h.mu.Lock()
	defer h.mu.Unlock()
	return len(h.players)
}

// joinOwner is the player within the hub's own program: without it there's no hub.
func (h *Hub) joinOwner(name string) (*Client, error) {
	here, there := newLocalConnections()
	go h.serve(there, true, func() {})
	ctx, cancel := context.WithTimeout(context.Background(), helloTimeMost)
	defer cancel()
	return join(ctx, here, h.key, name)
}

// serve has one connection until its end. `joined` is told when it's a player's.
func (h *Hub) serve(c connection, owner bool, joined func()) {
	defer c.Close()
	late := time.AfterFunc(helloTimeMost, c.Close)
	kind, body, err := readFrame(c, mostOfHello)
	if !late.Stop() || err != nil || kind != saysHello || len(body) < helloSize {
		return
	}
	at := len(magic)
	if string(body[:at]) != magic {
		return
	}
	version, wants := binary.LittleEndian.Uint16(body[at:]), body[at+2]
	key, name := body[at+3:helloSize], body[helloSize:]
	switch {
	case version != Version:
		refuse(c, refusedVersion)
		return
	case subtle.ConstantTimeCompare(key, h.key[:]) != 1:
		refuse(c, refusedKey)
		return
	case wants == wantsToKnowSession:
		h.mu.Lock()
		description := h.description
		h.mu.Unlock()
		sayLast(c, sealed(append(newFrame(tellsDescription, len(description)), description...)))
		return
	case wants != wantsToJoin || !goodText(name):
		return
	}
	p := h.join(c, name, owner)
	if p == nil {
		refuse(c, refusedFull)
		return
	}
	joined()
	go h.receiveDatagrams(p)
	why := h.receive(p)
	h.remove(p, why)
	if why == GoneLost {
		return
	}
	// One that leaves has had it all and closes; one that's put out has a frame
	// to read first
	linger(c, p.stream)
}

// linger lets a connection's last frames arrive. The other side closes when it has
// them.
func linger(c connection, stream *queue) {
	over := time.NewTimer(lingerTime)
	defer over.Stop()
	select {
	case <-stream.finished:
	case <-over.C:
		return
	}
	select {
	case <-c.Context().Done():
	case <-over.C:
	}
}

func refuse(c connection, why byte) {
	sayLast(c, sealed(append(newFrame(tellsRefused, 1), why)))
}

// sayLast is for those who aren't in the session.
func sayLast(c connection, frame []byte) {
	stream := newQueue()
	stream.end(&outgoing{bytes: frame})
	go writeStream(c, stream)
	linger(c, stream)
}

func (h *Hub) join(c connection, name []byte, owner bool) *player {
	h.mu.Lock()
	defer h.mu.Unlock()
	if h.ended || len(h.players) >= PlayersMost {
		return nil
	}
	h.last++
	p := &player{number: h.last, name: name, conn: c, stream: newQueue(), datagrams: newQueue(), budget: newBudget()}
	if len(h.players) == 0 {
		h.host = p.number
	}
	if owner {
		h.owner = p.number
	}
	if h.description != nil {
		p.tell(sealed(append(newFrame(tellsDescription, len(h.description)), h.description...)))
	}
	p.tell(sealed(appendNumber(appendNumber(newFrame(tellsWelcome, 8), p.number), h.host)))
	came := cameFrame(p)
	for _, other := range h.players {
		p.tell(cameFrame(other))
		if other.hasData {
			p.tell(dataFrame(other))
		}
		other.tell(came)
	}
	h.players = append(h.players, p)
	go writeStream(c, p.stream)
	go writeDatagrams(c, p.datagrams, p.stream, func(datagram []byte) []byte {
		return messageFrame(datagram[:datagramHeaderSize], 0, datagram[datagramHeaderSize:])
	})
	return p
}

func (p *player) tell(frame []byte) { p.stream.push(&outgoing{bytes: frame}) }

func cameFrame(p *player) []byte {
	return sealed(append(appendNumber(newFrame(tellsCame, 4+len(p.name)), p.number), p.name...))
}

func dataFrame(p *player) []byte {
	return sealed(append(appendNumber(newFrame(tellsData, 4+len(p.data)), p.number), p.data...))
}

func messageFrame(from []byte, sure byte, message []byte) []byte {
	frame := append(newFrame(tellsMessage, 5+len(message)), from...)
	return sealed(append(append(frame, sure), message...))
}

// receive reads a player's frames until it's gone, and says why it is.
func (h *Hub) receive(p *player) int {
	stop := make(chan struct{})
	defer close(stop)
	go func() {
		select {
		case <-p.conn.Context().Done():
		case <-stop:
		}
		p.budget.close()
	}()
	messages, bytes := newRate(messagesPerSecond), newRate(bytesPerSecond)
	for {
		kind, body, err := readFrame(p.conn, mostOfClients)
		if err != nil {
			return GoneLost
		}
		if kind == saysBye {
			return GoneLeft
		}
		if wait := max(messages.wait(1), bytes.wait(len(body))); wait > 0 {
			select {
			case <-time.After(wait):
			case <-p.conn.Context().Done():
				return GoneLost
			}
		}
		if !h.handle(p, kind, body) {
			return GoneLost
		}
	}
}

// handle does what one frame says. False: it makes no sense, or the player is gone.
func (h *Hub) handle(p *player, kind byte, body []byte) bool {
	switch kind {
	case saysMessage:
		if len(body) < 9+1 || body[8] > 1 {
			return false
		}
		number, to, message := numberAt(body), numberAt(body[4:]), body[9:]
		if number < 1 {
			return false
		}
		frame := messageFrame(appendNumber(nil, p.number), body[8], message)
		if body[8] == 0 {
			h.passLoose(p, to, func(q *player) {
				q.stream.pushLoose(&outgoing{bytes: frame, expires: time.Now().Add(looseTime)}, looseItemsMost, looseBytesMost)
			})
			return true
		}
		return h.pass(p, to, frame, func(good bool) []byte {
			done := byte(0)
			if good || to == All {
				done = 1
			}
			return sealed(append(appendNumber(newFrame(tellsDone, 5), number), done))
		})
	case saysChat:
		if len(body) < 4+1 || !goodText(body[4:]) {
			return false
		}
		frame := append(appendNumber(newFrame(tellsChat, len(body)), p.number), body[4:]...)
		return h.pass(p, numberAt(body), sealed(frame), nil)
	case saysData:
		h.mu.Lock()
		p.data, p.hasData = body, true
		h.mu.Unlock()
		return h.pass(p, All, dataFrame(p), nil)
	case saysDescription:
		h.mu.Lock()
		if !h.isHost(p) { // (it may have been when it said so)
			h.mu.Unlock()
			return true
		}
		h.description = body
		h.mu.Unlock()
		return h.pass(p, All, sealed(append(newFrame(tellsDescription, len(body)), body...)), nil)
	case saysPutOut:
		if len(body) != 4 {
			return false
		}
		h.putOut(p, numberAt(body))
		return true
	}
	return false
}

// isHost says whether a player is in the session and its host. With the lock held.
func (h *Hub) isHost(p *player) bool {
	return p.number == h.host && slices.Contains(h.players, p)
}

// receivers are those a message is for: nobody, when its sender isn't in the session
// any more. With the lock held.
func (h *Hub) receivers(from *player, to int) (found []*player) {
	if !slices.Contains(h.players, from) {
		return nil
	}
	for _, p := range h.players {
		if p != from && (to == All || to == p.number) {
			found = append(found, p)
		}
	}
	return found
}

// pass gives a frame to those it's for, surely. `answer`, if there's one, is what the
// sender is told when all have it or are gone; `good`: at least one has it. The
// sender's budget has the frame until then.
func (h *Hub) pass(from *player, to int, frame []byte, answer func(good bool) []byte) bool {
	if !from.budget.take(len(frame)) {
		return false
	}
	var left atomic.Int32
	var good atomic.Bool
	free := func(bool) { from.budget.give(len(frame)) }
	finished := func(written bool) {
		if written {
			good.Store(true)
		}
		if left.Add(-1) > 0 {
			return
		}
		if answer == nil {
			free(true)
		} else if !from.stream.push(&outgoing{bytes: answer(good.Load()), finished: free}) {
			free(false)
		}
	}
	left.Store(1) // this function's own, so that it isn't over before all are told
	h.mu.Lock()
	for _, p := range h.receivers(from, to) {
		left.Add(1)
		if !p.stream.push(&outgoing{bytes: frame, finished: finished}) {
			left.Add(-1)
		}
	}
	h.mu.Unlock()
	finished(false)
	return true
}

// passLoose gives those it's for something that may be lost.
func (h *Hub) passLoose(from *player, to int, give func(*player)) {
	h.mu.Lock()
	defer h.mu.Unlock()
	for _, p := range h.receivers(from, to) {
		give(p)
	}
}

func (h *Hub) receiveDatagrams(p *player) {
	messages, bytes := newRate(messagesPerSecond), newRate(bytesPerSecond)
	for {
		datagram, err := p.conn.ReceiveDatagram(p.conn.Context())
		if err != nil {
			return
		}
		if len(datagram) <= datagramHeaderSize || !messages.allows(1) || !bytes.allows(len(datagram)) {
			continue
		}
		to := numberAt(datagram)
		out := append(appendNumber(make([]byte, 0, len(datagram)), p.number), datagram[datagramHeaderSize:]...)
		h.passLoose(p, to, func(q *player) {
			q.datagrams.pushLoose(&outgoing{bytes: out, expires: time.Now().Add(looseTime)}, looseItemsMost, looseBytesMost)
		})
	}
}

func (h *Hub) putOut(by *player, number int) {
	h.mu.Lock()
	var out *player
	if h.isHost(by) && number != by.number {
		for _, p := range h.players {
			if p.number == number {
				out = p
			}
		}
	}
	h.mu.Unlock()
	if out != nil {
		h.remove(out, GonePutOut)
	}
}

func outFrame(why byte) *outgoing {
	return &outgoing{bytes: sealed(append(newFrame(tellsOut, 1), why))}
}

// remove takes a player out, tells the others, and names a new host if it was the
// host. Once only: the first reason counts.
func (h *Hub) remove(p *player, why int) {
	h.mu.Lock()
	at := slices.Index(h.players, p)
	if at < 0 || h.ended {
		h.mu.Unlock()
		return
	}
	if p.number == h.owner {
		h.mu.Unlock()
		h.End()
		return
	}
	h.players = slices.Delete(h.players, at, at+1)
	newHost := 0
	if h.host == p.number {
		h.host = 0
		if len(h.players) > 0 {
			h.host = h.players[0].number
			newHost = h.host
		}
	}
	frame := sealed(appendNumber(append(appendNumber(newFrame(tellsGone, 9), p.number), byte(why)), newHost))
	for _, other := range h.players {
		other.tell(frame)
	}
	if len(h.players) == 0 { // the session is over; the next one to come begins another
		h.last, h.description = 0, nil
	}
	h.mu.Unlock()
	p.datagrams.close()
	if why == GonePutOut {
		p.stream.closeWith(outFrame(LostPutOut))
		// It has a moment to read that; what it says now goes nowhere
		time.AfterFunc(lingerTime, p.conn.Close)
	} else {
		p.stream.close()
	}
}

// End ends the session for all that are in it: they're told, after what was still
// on its way to them, for a second at most. It waits for that, whoever began it.
func (h *Hub) End() {
	h.mu.Lock()
	if h.ended {
		h.mu.Unlock()
		<-h.over
		return
	}
	h.ended = true
	defer close(h.over)
	players := h.players
	h.players = nil
	h.mu.Unlock()
	var all sync.WaitGroup
	for _, p := range players {
		p.datagrams.close()
		p.stream.end(outFrame(LostEnded))
		all.Go(func() {
			linger(p.conn, p.stream)
			p.conn.Close()
		})
	}
	all.Wait()
}
