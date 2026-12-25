// The hub and the client as a library for the native game: what's behind
// port/net/link.h, by way of port/net/hublink.cpp. The functions here are
// link.h's, but that those that can fail also take room for what went wrong.
package main

/*
#cgo CFLAGS: -I${SRCDIR}/../..
#include "link.h"
*/
import "C"

import (
	"errors"
	"io"
	"log"
	"runtime"
	"sync"
	"time"
	"unsafe"

	"moon2510/hub"
)

// The number of what hublink.cpp and this library agree on: up by one with each
// change of the functions below.
const libraryVersion = 2

// The game's one session.
var (
	mu       sync.RWMutex
	client   *hub.Client
	server   *hub.Server // with link_host only
	starting bool
	leaving  chan struct{} // closed when the session before is all over
)

var (
	errSession = errors.New("there's a session already")
	errNone    = errors.New("there's no session")
	errRoom    = errors.New("there's no room for the invite")
)

func main() {}

func init() {
	log.SetOutput(io.Discard) // quic-go's advice about socket buffers
	runtime.GOMAXPROCS(min(4, runtime.NumCPU()))
}

// put copies bytes to the game's buffer if they fit, and gives their size.
func put(to unsafe.Pointer, room C.int, bytes []byte) C.int {
	if len(bytes) > 0 && len(bytes) <= int(room) && to != nil {
		copy(unsafe.Slice((*byte)(to), len(bytes)), bytes)
	}
	return C.int(len(bytes))
}

// got are the game's bytes, copied. Nil where the size makes no sense.
func got(from unsafe.Pointer, size C.int) []byte {
	if size <= 0 || from == nil {
		return nil
	}
	return append([]byte(nil), unsafe.Slice((*byte)(from), int(size))...)
}

// fail puts what went wrong in the game's buffer, with a 0 after it.
func fail(err error, wrong *C.char, room C.int) C.int {
	if room > 0 {
		text := unsafe.Slice((*byte)(unsafe.Pointer(wrong)), int(room))
		text[copy(text[:room-1], err.Error())] = 0
	}
	return 0
}

func answer(err error, wrong *C.char, room C.int) C.int {
	if err != nil {
		return fail(err, wrong, room)
	}
	return 1
}

// begin makes sure that only one session begins, and that the one before is over.
func begin() error {
	mu.Lock()
	defer mu.Unlock()
	if client != nil || starting {
		return errSession
	}
	starting = true
	before := leaving
	if before != nil {
		mu.Unlock()
		<-before
		mu.Lock()
	}
	return nil
}

func begun(c *hub.Client, s *hub.Server) {
	mu.Lock()
	defer mu.Unlock()
	client, server, starting = c, s, false
}

func current() *hub.Client {
	mu.RLock()
	defer mu.RUnlock()
	return client
}

//export moon_net_version
func moon_net_version() C.int { return libraryVersion }

//export moon_net_host
func moon_net_host(listen, name, invite *C.char, inviteSize C.int, wrong *C.char, room C.int) C.int {
	if err := begin(); err != nil {
		return fail(err, wrong, room)
	}
	s, c, err := hub.Host(C.GoString(listen), C.GoString(name))
	if err != nil {
		begun(nil, nil)
		return fail(err, wrong, room)
	}
	text := append([]byte(s.Invite()), 0)
	if len(text) > int(inviteSize) {
		begun(nil, nil)
		leave(c, s)
		return fail(errRoom, wrong, room)
	}
	put(unsafe.Pointer(invite), inviteSize, text)
	begun(c, s)
	return 1
}

//export moon_net_join
func moon_net_join(invite, name *C.char, wrong *C.char, room C.int) C.int {
	if err := begin(); err != nil {
		return fail(err, wrong, room)
	}
	c, err := hub.Join(C.GoString(invite), C.GoString(name))
	begun(c, nil)
	return answer(err, wrong, room)
}

//export moon_net_own_player
func moon_net_own_player() C.int {
	if c := current(); c != nil {
		return C.int(c.Own())
	}
	return 0
}

//export moon_net_host_player
func moon_net_host_player() C.int {
	if c := current(); c != nil {
		return C.int(c.Host())
	}
	return 0
}

//export moon_net_send
func moon_net_send(to C.int, data unsafe.Pointer, size C.int, sure C.int, wrong *C.char, room C.int) C.int {
	c := current()
	if c == nil {
		return fail(errNone, wrong, room)
	}
	if size > hub.MessageMost { // (before it's copied)
		size = 0
	}
	number, err := c.Send(int(to), got(data, size), sure != 0)
	if err != nil {
		return fail(err, wrong, room)
	}
	return C.int(number)
}

//export moon_net_cancel
func moon_net_cancel(message C.int) C.int {
	if c := current(); c != nil && c.Cancel(int(message)) {
		return 1
	}
	return 0
}

//export moon_net_waiting
func moon_net_waiting() C.int {
	if c := current(); c != nil {
		return C.int(c.Waiting())
	}
	return 0
}

//export moon_net_next
func moon_net_next(event *C.LinkEvent, buffer unsafe.Pointer, size C.int) C.int {
	*event = C.LinkEvent{}
	c := current()
	if c == nil {
		return 0
	}
	next, taken := c.Next(func(e hub.Event) bool { return len(e.Bytes) == 0 || len(e.Bytes) <= int(size) && buffer != nil })
	if next.Kind == hub.Nothing {
		return 0
	}
	event.kind, event.player, event.value = C.int(next.Kind), C.int(next.Player), C.int(next.Value)
	event.size = C.int(len(next.Bytes))
	if !taken {
		return -1
	}
	put(buffer, size, next.Bytes)
	return 1
}

//export moon_net_set_data
func moon_net_set_data(data unsafe.Pointer, size C.int, wrong *C.char, room C.int) C.int {
	return tell(size, hub.DataMost, data, wrong, room, (*hub.Client).SetData)
}

//export moon_net_describe
func moon_net_describe(data unsafe.Pointer, size C.int, wrong *C.char, room C.int) C.int {
	return tell(size, hub.DescriptionMost, data, wrong, room, (*hub.Client).Describe)
}

func tell(size, most C.int, data unsafe.Pointer, wrong *C.char, room C.int, say func(*hub.Client, []byte) error) C.int {
	c := current()
	if c == nil {
		return fail(errNone, wrong, room)
	}
	if size < 0 || size > most {
		return fail(errors.New("the size is beyond the limits"), wrong, room)
	}
	return answer(say(c, got(data, size)), wrong, room)
}

//export moon_net_player_data
func moon_net_player_data(player C.int, buffer unsafe.Pointer, size C.int) C.int {
	if c := current(); c != nil {
		return put(buffer, size, c.PlayerData(int(player)))
	}
	return 0
}

//export moon_net_description
func moon_net_description(buffer unsafe.Pointer, size C.int) C.int {
	if c := current(); c != nil {
		return put(buffer, size, c.Description())
	}
	return 0
}

//export moon_net_put_out
func moon_net_put_out(player C.int, wrong *C.char, room C.int) C.int {
	c := current()
	if c == nil {
		return fail(errNone, wrong, room)
	}
	return answer(c.PutOut(int(player)), wrong, room)
}

//export moon_net_chat
func moon_net_chat(to C.int, text *C.char, wrong *C.char, room C.int) C.int {
	c := current()
	if c == nil {
		return fail(errNone, wrong, room)
	}
	return answer(c.Say(int(to), []byte(C.GoString(text))), wrong, room)
}

// leave has a client leave, and the hub it had with it.
func leave(c *hub.Client, s *hub.Server) {
	over := make(chan struct{})
	mu.Lock()
	leaving = over
	mu.Unlock()
	left := c.Close()
	go func() {
		<-left
		if s != nil {
			s.End()
		}
		close(over)
	}()
}

//export moon_net_close
func moon_net_close() {
	mu.Lock()
	c, s := client, server
	client, server = nil, nil
	mu.Unlock()
	if c != nil {
		leave(c, s)
	}
}

// moon_net_finish is for the program's end: link_close, and the wait for it.
//
//export moon_net_finish
func moon_net_finish() {
	moon_net_close()
	mu.Lock()
	over := leaving
	mu.Unlock()
	if over != nil {
		select {
		case <-over:
		case <-time.After(2 * time.Second):
		}
	}
}
