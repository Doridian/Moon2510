package hub

import (
	"sync"
	"time"
)

// The hub's limits for what one player sends. A game needs a few dozen messages
// a second; these are far above and only stop a flood.
const (
	// What the hub keeps for one sender until its receivers have it. Beyond
	// this it doesn't read on: only the sender waits
	keptBytesMost    = 4 * MessageMost
	keptMessagesMost = 4096
	// Datagrams beyond these are dropped, frames wait
	messagesPerSecond = 4000
	bytesPerSecond    = 4 << 20
	// What waits for one receiver of messages that may be lost
	looseItemsMost = 512
	looseBytesMost = 4 * MessageMost
)

// A budget is what a sender may have waiting in the hub.
type budget struct {
	mu       sync.Mutex
	changed  sync.Cond
	bytes    int
	messages int
	closed   bool
}

func newBudget() *budget {
	b := &budget{}
	b.changed.L = &b.mu
	return b
}

// take waits until there's room. False: the sender is gone.
func (b *budget) take(bytes int) bool {
	b.mu.Lock()
	defer b.mu.Unlock()
	for !b.closed && (b.bytes >= keptBytesMost || b.messages >= keptMessagesMost) {
		b.changed.Wait()
	}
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

// A rate allows so much a second, and twice that at once. For one goroutine.
type rate struct {
	perSecond float64
	left      float64
	at        time.Time
}

func newRate(perSecond float64) *rate {
	return &rate{perSecond: perSecond, left: 2 * perSecond, at: time.Now()}
}

func (r *rate) refill() {
	now := time.Now()
	r.left = min(2*r.perSecond, r.left+now.Sub(r.at).Seconds()*r.perSecond)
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
