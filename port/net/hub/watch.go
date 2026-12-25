package hub

import (
	"sync/atomic"
	"time"
)

// What the hub knows of how a player takes what's sent to it.
type watched struct {
	written atomic.Int64 // the bytes of the stream that the player has taken

	// watch's own
	heard   uint64    // the packets that had come
	heardAt time.Time // when the last of them had
	backAt  time.Time // when the last break in the network was over
	takes   [int(slowTime / watchEvery)]int64
	at      int
}

// look says whether a player is too slow for the others: `hostHeld`, for the host to
// go on. Every watchEvery.
func (p *player) look(now time.Time, hostHeld bool) bool {
	w := &p.watched
	if heard := p.conn.Heard(); heard != w.heard {
		if now.Sub(w.heardAt) >= breakTime {
			w.backAt = now
		}
		w.heard, w.heardAt = heard, now
	}
	written := w.written.Load()
	since, waiting := p.stream.oldest()
	w.takes[w.at%len(w.takes)] = written
	w.at++
	if !waiting {
		return false
	}
	if w.backAt.After(since) {
		since = w.backAt
	}
	slowly := func(over time.Duration) bool {
		back := min(int(over/watchEvery), len(w.takes)) - 1
		if now.Sub(since) < over || w.at <= back {
			return false
		}
		before := w.takes[(w.at-1-back)%len(w.takes)]
		return float64(written-before) < slowBytesPerSecond*(time.Duration(back)*watchEvery).Seconds()
	}
	answers := now.Sub(w.heardAt) < breakTime
	return answers && slowly(slowTime) || hostHeld && slowly(slowTimeHoldsHost)
}

// watch takes out those that hold what others say: they're connected and don't take it, or
// so slowly that it never ends.
func (h *Hub) watch() {
	every := time.NewTicker(watchEvery)
	defer every.Stop()
	for {
		select {
		case <-h.over:
			return
		case <-every.C:
		}
		now := time.Now()
		h.mu.Lock()
		hostHeld := false
		for _, p := range h.players {
			hostHeld = hostHeld || h.isHost(p) && p.budget.isBlocked()
		}
		var slow []*player
		for _, p := range h.players {
			if p.look(now, hostHeld) && p.number != h.owner { // (without its owner there's no hub)
				slow = append(slow, p)
			}
		}
		h.mu.Unlock()
		for _, p := range slow {
			h.remove(p, GoneLost)
			p.conn.Close()
		}
	}
}
