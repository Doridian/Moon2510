package hub

import (
	"sync"
	"time"
)

// The hub's limits for what one player sends, and for who doesn't take what others send.
const (
	// What the hub keeps for one sender until its receivers have it. Beyond
	// this it doesn't read on: only the sender waits
	keptBytesMost     = 4 * MessageMost
	keptBytesHostMost = 16 * MessageMost
	keptMessagesMost  = 4096

	// What a guest's messages may be a second on the hub's line, each counted once
	// for everyone it's for, with what the network adds to it: the unsure ones, the
	// rest are dropped; and the others, which wait. At once it may be more. The host
	// has several times that: all its turns go to all. For what a game needs, see
	// docs/NETPLAY.md, "Limits"
	looseBytesPerSecond = 512 << 10
	sureBytesPerSecond  = 1 << 20
	bytesAtOnce         = 4 << 20
	hostTimes           = 4
	messageCosts        = 60 // the headers of IP, UDP, QUIC and ours, and the seal

	// What waits for one receiver of messages that may be lost
	looseItemsMost = 512
	looseBytesMost = 4 * MessageMost

	// A player is out when something has waited so long for it although it answers,
	// and it took less than this meanwhile (64 kbit/s); sooner when the host can't
	// go on for it, whether it answers or not. Those who don't answer at all have the
	// connection's own time (silenceMost)
	slowTime           = 8 * time.Second
	slowTimeHoldsHost  = 3 * time.Second
	slowBytesPerSecond = 8 << 10
	watchEvery         = 500 * time.Millisecond
	// Longer than this without a word is a break in the network, after which a
	// player has as long again, and then its time anew. (Longer than from one sign of life to the next)
	breakTime = 5 * time.Second
)

// A budget is what a sender may have waiting in the hub.
type budget struct {
	mu       sync.Mutex
	changed  sync.Cond
	bytes    int
	messages int
	blocked  bool // the sender waits
	closed   bool
}

func newBudget() *budget {
	b := &budget{}
	b.changed.L = &b.mu
	return b
}

// take waits until there's less than `most`. False: the sender is gone.
func (b *budget) take(bytes, most int) bool {
	b.mu.Lock()
	defer b.mu.Unlock()
	for !b.closed && (b.bytes >= most || b.messages >= keptMessagesMost) {
		b.blocked = true
		b.changed.Wait()
	}
	b.blocked = false
	b.bytes += bytes
	b.messages++
	return !b.closed
}

func (b *budget) give(bytes int) {
	b.mu.Lock()
	defer b.mu.Unlock()
	b.bytes -= bytes
	b.messages--
	b.changed.Signal()
}

func (b *budget) close() {
	b.mu.Lock()
	defer b.mu.Unlock()
	b.closed = true
	b.changed.Broadcast()
}

func (b *budget) isBlocked() bool {
	b.mu.Lock()
	defer b.mu.Unlock()
	return b.blocked
}

// A rate allows so many bytes a second, and bytesAtOnce after a while without any. For
// one goroutine.
type rate struct {
	perSecond float64
	left      float64
	at        time.Time
}

func newRate(perSecond float64) *rate {
	return &rate{perSecond: perSecond, left: bytesAtOnce, at: time.Now()}
}

func (r *rate) refill() {
	now := time.Now()
	r.left = min(bytesAtOnce, r.left+now.Sub(r.at).Seconds()*r.perSecond)
	r.at = now
}

// allows takes `amount` if there's that much.
func (r *rate) allows(amount int) bool {
	r.refill()
	if r.left < float64(amount) {
		return false
	}
	r.left -= float64(amount)
	return true
}

// wait takes `amount` and says how long to wait before going on.
func (r *rate) wait(amount int) time.Duration {
	r.refill()
	r.left -= float64(amount)
	if r.left >= 0 {
		return 0
	}
	return time.Duration(-r.left / r.perSecond * float64(time.Second))
}
