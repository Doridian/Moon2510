package hub

import (
	"context"
	"errors"
	"net"
	"time"
)

// A connection is what a client and the hub have between them: a stream each way
// and datagrams. Over WebTransport, or within the program for the hub's own player.
type connection interface {
	Read([]byte) (int, error)
	Write([]byte) (int, error)
	SetWriteDeadline(time.Time) error
	// CloseWrite ends the stream's own direction, after what was written.
	CloseWrite() error
	// SendDatagram may wait. errTooLarge: it has to go by the stream.
	SendDatagram([]byte) error
	ReceiveDatagram(context.Context) ([]byte, error)
	// Close ends it all; what the other side hasn't got yet is lost.
	Close()
	// Context is over when the connection is, by either side.
	Context() context.Context
}

var errTooLarge = errors.New("too large for a datagram")

// A localConnection is one end of a connection within the program.
type localConnection struct {
	reads, writes net.Conn
	in, out       chan []byte
	ctx           context.Context
	cancel        context.CancelFunc
}

func newLocalConnections() (one, other *localConnection) {
	ctx, cancel := context.WithCancel(context.Background())
	here, there := net.Pipe()
	back, forth := net.Pipe()
	to, from := make(chan []byte, 256), make(chan []byte, 256)
	one = &localConnection{reads: back, writes: here, in: from, out: to, ctx: ctx, cancel: cancel}
	other = &localConnection{reads: there, writes: forth, in: to, out: from, ctx: ctx, cancel: cancel}
	context.AfterFunc(ctx, func() {
		for _, end := range []net.Conn{here, there, back, forth} {
			end.Close()
		}
	})
	return one, other
}

func (c *localConnection) Read(to []byte) (int, error)     { return c.reads.Read(to) }
func (c *localConnection) Write(bytes []byte) (int, error) { return c.writes.Write(bytes) }
func (c *localConnection) SetWriteDeadline(until time.Time) error {
	return c.writes.SetWriteDeadline(until)
}
func (c *localConnection) CloseWrite() error        { return c.writes.Close() }
func (c *localConnection) Close()                   { c.cancel() }
func (c *localConnection) Context() context.Context { return c.ctx }

func (c *localConnection) SendDatagram(bytes []byte) error {
	select {
	case c.out <- bytes:
	default: // full: it's lost, as anywhere
	}
	return nil
}

func (c *localConnection) ReceiveDatagram(ctx context.Context) ([]byte, error) {
	select {
	case bytes := <-c.in:
		return bytes, nil
	case <-c.ctx.Done():
		return nil, c.ctx.Err()
	case <-ctx.Done():
		return nil, ctx.Err()
	}
}

// writeStream writes a connection's stream, from its queue. At the queue's end, so is
// this direction of the stream.
func writeStream(c connection, stream *queue) {
	stream.write(func(o *outgoing) error {
		c.SetWriteDeadline(time.Now().Add(writeTimeMost))
		_, err := c.Write(o.bytes)
		if err != nil {
			c.Close()
		}
		return err
	})
	c.CloseWrite()
}

// writeDatagrams sends a connection's datagrams, from their queue. One that turns out
// too large goes to the stream's queue, as the frame that frameOf makes of it.
func writeDatagrams(c connection, datagrams, stream *queue, frameOf func(datagram []byte) []byte) {
	datagrams.write(func(o *outgoing) error {
		err := c.SendDatagram(o.bytes)
		if errors.Is(err, errTooLarge) {
			stream.pushLoose(&outgoing{bytes: frameOf(o.bytes), expires: o.expires}, looseItemsMost, looseBytesMost)
			return nil
		}
		return err
	})
}

const (
	// A frame that takes longer than this to be taken means that nobody reads
	writeTimeMost = 60 * time.Second
	// A message that may be lost is, when it hasn't left by then
	looseTime = 2 * time.Second
	// How long what's still to be said may take when a connection ends
	lingerTime = time.Second
	// How long somebody connected may take to say hello
	helloTimeMost = 5 * time.Second
)
