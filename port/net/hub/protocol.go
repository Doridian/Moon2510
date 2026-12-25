// Package hub passes the messages of a network game between its programs
// (docs/NETPLAY.md, "The hub"): the hub itself, the client that every program
// has, and what they say to each other over WebTransport.
//
// Everything that has to arrive goes over one stream that the client opens, in
// frames: a kind (a byte), the size of what follows (4 bytes, little-endian as
// all numbers here), and that. Messages that may be lost are datagrams, and
// frames where they are too large for one. A second stream has what the host says of the
// session while the first is held up: players put out, the description.
package hub

import (
	"encoding/binary"
	"errors"
	"fmt"
	"io"
	"unicode/utf8"
)

// Version is the protocol's: programs of different ones don't play together.
const Version = 2

// The most of each, as port/net/link.h has them.
const (
	PlayersMost     = 16
	MessageMost     = 0x40000
	DataMost        = 256
	DescriptionMost = 0x1000
	ChatMost        = 1024
	NameMost        = 64
	InviteMost      = 512
	WaitingMost     = 0x1000000
)

// All is every other player, as the one a message is for.
const All = -1

const magic = "MOON2510"

const (
	headerSize = 5
	keySize    = 16
	helloSize  = len(magic) + 2 + 1 + keySize // and the name
)

// What a client says.
const (
	saysHello       = 1 // magic, version (2), what it wants (1), the invite's key (16), its name
	saysMessage     = 2 // its number (4), who it's for (4), 1 for sure (1), the message
	saysData        = 3 // the player's data
	saysChat        = 4 // who it's for (4), the text
	saysPutOut      = 5 // a player (4)
	saysDescription = 6 // its number, rising (4), the session's description: one stream may pass the other
	saysBye         = 7 // nothing: it leaves
)

// What a hello wants.
const (
	wantsToJoin        = 0
	wantsToKnowSession = 1 // the description alone, without joining
)

// What the hub says.
const (
	tellsWelcome     = 1  // the player's number (4), the host's (4)
	tellsRefused     = 2  // why (1)
	tellsCame        = 3  // a player (4), its name
	tellsGone        = 4  // a player (4), why (1), the new host or 0 (4)
	tellsData        = 5  // a player (4), its data
	tellsChat        = 6  // a player (4), the text
	tellsMessage     = 7  // a player (4), 1 for sure (1), the message
	tellsDone        = 8  // a message's number (4), 1 written, 0 its player is gone (1)
	tellsDescription = 9  // the session's description
	tellsOut         = 10 // why (1): the last there is
	tellsInvite      = 11 // to the host: the invite that's good from now on
)

// A datagram: who it's for (to the hub) or from (from it) (4), the message.
const datagramHeaderSize = 4

// Why a player is gone.
const (
	GoneLeft   = 1
	GonePutOut = 2
	GoneLost   = 3
)

// Why this program isn't in the session any more.
const (
	LostConnection = 1
	LostPutOut     = 2
	LostEnded      = 3
)

const (
	refusedVersion = 1
	refusedKey     = 2
	refusedFull    = 3
	refusedAddress = 4
)

var errNonsense = errors.New("what came makes no sense")

func appendNumber(to []byte, number int) []byte {
	return binary.LittleEndian.AppendUint32(to, uint32(int32(number)))
}

// numberAt is a number of 4 bytes, with its sign.
func numberAt(bytes []byte) int {
	return int(int32(binary.LittleEndian.Uint32(bytes)))
}

// newFrame begins a frame with room for what follows; sealed ends it.
func newFrame(kind byte, room int) []byte {
	return append(make([]byte, 0, headerSize+room), kind, 0, 0, 0, 0)
}

func sealed(frame []byte) []byte {
	binary.LittleEndian.PutUint32(frame[1:], uint32(len(frame)-headerSize))
	return frame
}

// readFrame reads the next frame. One that's larger than its kind may be is an
// error before any room is made for it.
func readFrame(from io.Reader, mostOf func(kind byte) int) (kind byte, body []byte, err error) {
	var header [headerSize]byte
	if _, err := io.ReadFull(from, header[:]); err != nil {
		return 0, nil, err
	}
	size := binary.LittleEndian.Uint32(header[1:])
	if most := mostOf(header[0]); most < 0 || size > uint32(most) {
		return 0, nil, fmt.Errorf("%w: a frame of kind %d with %d bytes", errNonsense, header[0], size)
	}
	body = make([]byte, size)
	if _, err := io.ReadFull(from, body); err != nil {
		return 0, nil, err
	}
	return header[0], body, nil
}

func mostOfHello(kind byte) int {
	if kind == saysHello {
		return helloSize + NameMost
	}
	return -1
}

func mostOfClients(kind byte) int {
	switch kind {
	case saysMessage:
		return 9 + MessageMost
	case saysData:
		return DataMost
	case saysChat:
		return 4 + ChatMost
	case saysPutOut:
		return 4
	case saysDescription:
		return 4 + DescriptionMost
	case saysBye:
		return 0
	}
	return -1
}

func mostOfHubs(kind byte) int {
	switch kind {
	case tellsWelcome:
		return 8
	case tellsRefused, tellsOut:
		return 1
	case tellsCame:
		return 4 + NameMost
	case tellsGone:
		return 9
	case tellsData:
		return 4 + DataMost
	case tellsChat:
		return 4 + ChatMost
	case tellsMessage:
		return 5 + MessageMost
	case tellsDone:
		return 5
	case tellsDescription:
		return DescriptionMost
	case tellsInvite:
		return InviteMost - 1
	}
	return -1
}

// mostOfControl is for the second stream, which is only read for what the host says of
// the session.
func mostOfControl(kind byte) int {
	if kind == saysPutOut || kind == saysDescription {
		return mostOfClients(kind)
	}
	return -1
}

// goodText says whether bytes are a text as names and chat have it: UTF-8
// without a 0 in it.
func goodText(text []byte) bool {
	for _, b := range text {
		if b == 0 {
			return false
		}
	}
	return utf8.Valid(text)
}
