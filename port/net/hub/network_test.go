package hub

import (
	"math/rand/v2"
	"net"
	"sync"
	"testing"
	"time"
)

// A badNetwork stands between clients and a hub, on loopback: it loses packets, holds
// them up and so changes their order, or takes none at all.
type badNetwork struct {
	socket *net.UDPConn
	hub    *net.UDPAddr

	mu      sync.Mutex
	random  *rand.Rand
	loss    float64
	delay   time.Duration
	spread  time.Duration
	cut     bool
	clients map[string]*net.UDPConn
	passed  int
	lost    int
}

func newBadNetwork(t *testing.T, hub string, seed uint64, loss float64, delay, spread time.Duration) *badNetwork {
	t.Helper()
	to, err := net.ResolveUDPAddr("udp", hub)
	if err != nil {
		t.Fatal(err)
	}
	socket, err := net.ListenUDP("udp", &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1)})
	if err != nil {
		t.Fatal(err)
	}
	n := &badNetwork{socket: socket, hub: to, random: rand.New(rand.NewPCG(seed, 1)), loss: loss, delay: delay,
		spread: spread, clients: map[string]*net.UDPConn{}}
	go n.run()
	t.Cleanup(func() {
		socket.Close()
		n.mu.Lock()
		defer n.mu.Unlock()
		for _, c := range n.clients {
			c.Close()
		}
	})
	return n
}

func (n *badNetwork) address() string { return n.socket.LocalAddr().String() }

func (n *badNetwork) set(cut bool) {
	n.mu.Lock()
	defer n.mu.Unlock()
	n.cut = cut
}

func (n *badNetwork) pass(packet []byte, write func([]byte)) {
	n.mu.Lock()
	lost := n.cut || n.random.Float64() < n.loss
	wait := n.delay + time.Duration(n.random.Float64()*float64(n.spread))
	if lost {
		n.lost++
	} else {
		n.passed++
	}
	n.mu.Unlock()
	if lost {
		return
	}
	copied := append([]byte(nil), packet...)
	time.AfterFunc(wait, func() { write(copied) })
}

func (n *badNetwork) run() {
	room := make([]byte, 65536)
	for {
		size, from, err := n.socket.ReadFromUDP(room)
		if err != nil {
			return
		}
		n.mu.Lock()
		out := n.clients[from.String()]
		n.mu.Unlock()
		if out == nil {
			if out, err = net.DialUDP("udp", nil, n.hub); err != nil {
				return
			}
			n.mu.Lock()
			n.clients[from.String()] = out
			n.mu.Unlock()
			go func() {
				room := make([]byte, 65536)
				for {
					size, err := out.Read(room)
					if err != nil {
						return
					}
					n.pass(room[:size], func(packet []byte) { n.socket.WriteToUDP(packet, from) })
				}
			}()
		}
		n.pass(room[:size], func(packet []byte) { out.Write(packet) })
	}
}
