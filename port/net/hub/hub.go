package hub

import (
	"context"
	"crypto/rand"
	"crypto/subtle"
	"encoding/binary"
	"errors"
	"slices"
	"sync"
	"sync/atomic"
	"time"
)

// A Hub is one session: it numbers the players, passes their messages on and
// says who the host is. All it tells the players it tells them in one order.
type Hub struct {
	// How many players may come from one address; 0: any number
	playersOfAddress int
	// The invite with a key, for the host; nil where nobody is invited. Called with
	// the lock held
	invite func(key [keySize]byte) string
	// Has something in it when there's another invite than before
	changed chan struct{}

	mu          sync.Mutex
	key         [keySize]byte // of the invite that's good now
	players     []*player     // by their numbers, rising
	last        int           // the last number given
	host        int
	owner       int // the player whose going ends the hub, or 0
	description []byte
	ended       bool
	over        chan struct{}  // closed when all have been told of the end
	out         sync.WaitGroup // those put out, until they've been told: End waits for them
}

type player struct {
	number    int
	name      []byte
	data      []byte
	hasData   bool
	described int // the number of its last description
	conn      connection
	stream    *queue
	datagrams *queue
	budget    *budget
	watched   watched
}

// New makes a hub without players.
func New() *Hub {
	h := &Hub{over: make(chan struct{}), changed: make(chan struct{}, 1)}
	rand.Read(h.key[:]) // (never fails: it ends the program instead)
	go h.watch()
	return h
}

// newKey makes the invites there are no good any more, and tells the host of the one
// that is. With the lock held.
func (h *Hub) newKey() {
	rand.Read(h.key[:])
	h.tellInvite()
	select {
	case h.changed <- struct{}{}:
	default:
	}
}

func (h *Hub) tellInvite() {
	if h.invite == nil {
		return
	}
	for _, p := range h.players {
		if p.number == h.host {
			text := h.invite(h.key)
			p.tell(sealed(append(newFrame(tellsInvite, len(text)), text...)))
		}
	}
}

// Invite is what others need to join, as of now; "" where nobody is invited.
func (h *Hub) Invite() string {
	h.mu.Lock()
	defer h.mu.Unlock()
	if h.invite == nil {
		return ""
	}
	return h.invite(h.key)
}

// Changed has something in it each time the invite has become another.
func (h *Hub) Changed() <-chan struct{} { return h.changed }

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
	h.mu.Lock()
	key := h.key
	h.mu.Unlock()
	return join(ctx, here, key, name)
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
	if version != Version {
		refuse(c, refusedVersion)
		return
	}
	if wants == wantsToKnowSession {
		h.mu.Lock()
		good, description := h.isKey(key), h.description
		h.mu.Unlock()
		if !good {
			refuse(c, refusedKey)
			return
		}
		sayLast(c, sealed(append(newFrame(tellsDescription, len(description)), description...)))
		return
	}
	if wants != wantsToJoin || !goodText(name) {
		return
	}
	p, why := h.join(c, key, name, owner)
	if p == nil {
		refuse(c, why)
		return
	}
	joined()
	go h.receiveDatagrams(p)
	go h.receiveControl(p)
	// (one that's put out has a frame to read first, and is heard until it closes)
	h.remove(p, h.receive(p))
}

// isKey compares a key with the invite's, in the same time whatever it is. With the
// lock held.
func (h *Hub) isKey(key []byte) bool { return subtle.ConstantTimeCompare(key, h.key[:]) == 1 }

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
	go writeStream(c, stream, new(atomic.Int64))
	linger(c, stream)
}

// join takes a player in, or says why not.
func (h *Hub) join(c connection, key, name []byte, owner bool) (p *player, why byte) {
	h.mu.Lock()
	defer h.mu.Unlock()
	if !h.isKey(key) {
		return nil, refusedKey
	}
	if h.ended || len(h.players) >= PlayersMost {
		return nil, refusedFull
	}
	if address := c.Address(); address.IsValid() && h.playersOfAddress > 0 {
		same := 0
		for _, other := range h.players {
			if other.conn.Address() == address {
				same++
			}
		}
		if same >= h.playersOfAddress {
			return nil, refusedAddress
		}
	}
	h.last++
	p = &player{number: h.last, name: name, conn: c, stream: newQueue(), datagrams: newQueue(), budget: newBudget()}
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
	go writeStream(c, p.stream, &p.watched.written)
	go writeDatagrams(c, p.datagrams, p.stream, func(datagram []byte) []byte {
		return messageFrame(datagram[:datagramHeaderSize], 0, datagram[datagramHeaderSize:])
	})
	return p, 0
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
	line := newRate(sureBytesPerSecond)
	for {
		kind, body, err := readFrame(p.conn, mostOfClients)
		if err != nil {
			return GoneLost
		}
		if kind == saysBye {
			return GoneLeft
		}
		to := All // (a player's data, the description)
		if kind == saysMessage && len(body) >= 8 {
			to = numberAt(body[4:])
		} else if kind == saysChat && len(body) >= 4 {
			to = numberAt(body)
		}
		if wait := line.wait(h.cost(p, to, len(body))); wait > 0 {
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

// cost is what a message takes of its sender's rate: nothing for the hub's owner.
func (h *Hub) cost(p *player, to, size int) int {
	h.mu.Lock()
	defer h.mu.Unlock()
	if p.number == h.owner {
		return 0
	}
	cost := (size + messageCosts) * max(1, len(h.receivers(p, to)))
	if h.isHost(p) {
		cost /= hostTimes
	}
	return cost
}

// receiveControl reads a player's second stream: what the host says there has an effect
// at once, whatever its messages wait for.
func (h *Hub) receiveControl(p *player) {
	from, err := p.conn.AcceptControl(p.conn.Context())
	if err != nil {
		return
	}
	for {
		kind, body, err := readFrame(from, mostOfControl)
		if errors.Is(err, errNonsense) || err == nil && kind == saysPutOut && len(body) != 4 {
			p.conn.Close()
		}
		if err != nil {
			return
		}
		if kind == saysPutOut {
			h.putOut(p, numberAt(body))
		} else if !h.describe(p, body) {
			p.conn.Close()
			return
		}
		select {
		case <-time.After(controlPause):
		case <-p.conn.Context().Done():
			return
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
		return h.describe(p, body)
	case saysPutOut:
		if len(body) != 4 {
			return false
		}
		h.putOut(p, numberAt(body))
		return true
	}
	return false
}

// describe sets the session's description and tells the others. False: it makes no
// sense.
func (h *Hub) describe(p *player, body []byte) bool {
	if len(body) < 4 {
		return false
	}
	number, description := numberAt(body), body[4:]
	h.mu.Lock()
	defer h.mu.Unlock()
	if !h.isHost(p) || number <= p.described { // (it may have been when it said so; a later one is there)
		return true
	}
	p.described = number
	h.description = description
	frame := sealed(append(newFrame(tellsDescription, len(description)), description...))
	for _, other := range h.receivers(p, All) {
		other.tell(frame)
	}
	return true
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
	h.mu.Lock()
	most := keptBytesMost
	if h.isHost(from) {
		most = keptBytesHostMost
	}
	h.mu.Unlock()
	if !from.budget.take(len(frame), most) {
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
	line := newRate(looseBytesPerSecond)
	for {
		datagram, err := p.conn.ReceiveDatagram(p.conn.Context())
		if err != nil {
			return
		}
		if len(datagram) <= datagramHeaderSize {
			continue
		}
		to := numberAt(datagram)
		if !line.allows(h.cost(p, to, len(datagram))) {
			continue
		}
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
	if len(h.players) == 0 || why == GonePutOut { // it had the invite
		h.newKey()
	} else if newHost != 0 {
		h.tellInvite()
	}
	if why == GonePutOut {
		h.out.Add(1) // (with the lock held: h.ended isn't set yet)
	}
	h.mu.Unlock()
	p.datagrams.close()
	if why == GonePutOut {
		p.stream.closeWith(outFrame(LostPutOut))
		// It has a moment to read that; what it says now goes nowhere
		go func() {
			defer h.out.Done()
			linger(p.conn, p.stream)
			p.conn.Close()
		}()
	} else {
		p.stream.close()
	}
}

// End ends the session for all that are in it: they're told, after what was still
// on its way to them, for a second at most. It waits for that, and until those put out
// just before have been told, whoever began it.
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
	h.out.Wait()
}
