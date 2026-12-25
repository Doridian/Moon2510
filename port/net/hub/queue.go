package hub

import (
	"sync"
	"time"
)

// An outgoing is something that waits to be written to one connection.
type outgoing struct {
	bytes   []byte
	expires time.Time // when it isn't worth sending any more; zero: never
	since   time.Time // when it was put in the queue
	// told once, with no lock held: true when it was written, false when it was
	// dropped. May be nil
	finished func(written bool)
}

func (o *outgoing) finish(written bool) {
	if o.finished != nil {
		o.finished(written)
	}
}

func (o *outgoing) expired(now time.Time) bool {
	return !o.expires.IsZero() && now.After(o.expires)
}

// A queue holds what waits to be written by one goroutine, its writer.
type queue struct {
	mu       sync.Mutex
	changed  sync.Cond
	items    []*outgoing
	bytes    int
	loose    int       // the bytes of those that can expire
	inHand   *outgoing // the one that the writer has, which isn't written yet
	ending   bool      // nothing more comes
	finished chan struct{}
}

func newQueue() *queue {
	q := &queue{finished: make(chan struct{})}
	q.changed.L = &q.mu
	return q
}

// push adds one at the end. False: the queue takes no more, and `finished` isn't
// called.
func (q *queue) push(o *outgoing) bool {
	q.mu.Lock()
	defer q.mu.Unlock()
	if q.ending {
		return false
	}
	q.add(o)
	return true
}

func (q *queue) add(o *outgoing) {
	o.since = time.Now()
	q.items = append(q.items, o)
	q.count(o, 1)
	q.changed.Signal()
}

func (q *queue) count(o *outgoing, times int) {
	q.bytes += times * len(o.bytes)
	if !o.expires.IsZero() {
		q.loose += times * len(o.bytes)
	}
}

// pushLoose adds one that can expire, if there are fewer than mostItems and it
// stays within mostBytes. Those that have expired make room first.
func (q *queue) pushLoose(o *outgoing, mostItems, mostBytes int) bool {
	q.mu.Lock()
	if q.ending {
		q.mu.Unlock()
		return false
	}
	var dropped []*outgoing
	if q.loose > 0 {
		now := time.Now()
		dropped = q.drop(func(other *outgoing) bool { return other.expired(now) })
	}
	good := len(q.items) < mostItems && q.loose+len(o.bytes) <= mostBytes
	if good {
		q.add(o)
	}
	q.mu.Unlock()
	finishAll(dropped)
	return good
}

// drop takes out all that `which` names, and gives them.
func (q *queue) drop(which func(*outgoing) bool) (dropped []*outgoing) {
	var kept []*outgoing
	for _, o := range q.items {
		if which(o) {
			dropped = append(dropped, o)
			q.count(o, -1)
		} else {
			kept = append(kept, o)
		}
	}
	if dropped != nil {
		q.items = kept
	}
	return dropped
}

func finishAll(dropped []*outgoing) {
	for _, o := range dropped {
		o.finish(false)
	}
}

// remove takes one out that the writer hasn't begun: false if it has.
func (q *queue) remove(o *outgoing) bool {
	q.mu.Lock()
	defer q.mu.Unlock()
	return len(q.drop(func(other *outgoing) bool { return other == o })) > 0
}

// next is the writer's: it waits for the next one. Nil: there won't be any. What
// it had before counts as gone.
func (q *queue) next() *outgoing {
	q.mu.Lock()
	defer q.mu.Unlock()
	q.inHand = nil
	for len(q.items) == 0 {
		if q.ending {
			return nil
		}
		q.changed.Wait()
	}
	o := q.items[0]
	q.items[0] = nil
	q.items = q.items[1:]
	q.count(o, -1)
	q.inHand = o
	return o
}

// write is the writer: it has `send` write one after the other until there are no
// more, or it fails. Then it drops the rest and closes `finished`.
func (q *queue) write(send func(*outgoing) error) {
	defer close(q.finished)
	for o := q.next(); o != nil; o = q.next() {
		if o.expired(time.Now()) {
			o.finish(false)
			continue
		}
		if err := send(o); err != nil {
			o.finish(false)
			q.close()
			q.mu.Lock()
			q.inHand = nil
			q.mu.Unlock()
			return
		}
		o.finish(true)
	}
}

// end lets the writer finish what's there, `last` after it. Nothing more is taken.
func (q *queue) end(last *outgoing) {
	q.mu.Lock()
	defer q.mu.Unlock()
	if q.ending {
		return
	}
	if last != nil {
		q.add(last)
	}
	q.ending = true
	q.changed.Broadcast()
}

// close drops what's there. The writer may still be at one.
func (q *queue) close() { q.closeWith(nil) }

// closeWith drops what's there and leaves the writer one last.
func (q *queue) closeWith(last *outgoing) {
	q.mu.Lock()
	dropped := q.drop(func(*outgoing) bool { return true })
	if last != nil && !q.ending {
		q.add(last)
	}
	q.ending = true
	q.changed.Broadcast()
	q.mu.Unlock()
	finishAll(dropped)
}

// waiting is how many haven't been written yet, and their bytes without the one the
// writer has.
func (q *queue) waiting() (items, bytes int) {
	q.mu.Lock()
	defer q.mu.Unlock()
	items = len(q.items)
	if q.inHand != nil {
		items++
	}
	return items, q.bytes
}

// oldest is since when the one at the front waits to be written; false: none does.
func (q *queue) oldest() (time.Time, bool) {
	q.mu.Lock()
	defer q.mu.Unlock()
	if q.inHand != nil {
		return q.inHand.since, true
	}
	if len(q.items) > 0 {
		return q.items[0].since, true
	}
	return time.Time{}, false
}
