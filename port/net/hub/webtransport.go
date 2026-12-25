package hub

import (
	"bytes"
	"context"
	"crypto/sha256"
	"crypto/subtle"
	"crypto/tls"
	"errors"
	"fmt"
	"net"
	"net/http"
	"net/netip"
	"strconv"
	"sync"
	"sync/atomic"
	"time"

	"github.com/quic-go/quic-go"
	"github.com/quic-go/quic-go/http3"
	"github.com/quic-go/webtransport-go"
)

const (
	// Connections that haven't joined yet: of all, of one address, and from how
	// many on a newcomer has to show first that its address is its own
	strangersMost          = 64
	strangersOfAddressMost = 8
	strangersTrusted       = 8
	strangerTimeMost       = 10 * time.Second
)

// errOtherCertificate is what a client says of a hub that isn't the invite's.
var errOtherCertificate = errors.New("the hub's certificate isn't the invite's")

// Nothing heard for this long, and a connection is lost. The library's own threads
// answer, so a game that loads or stands still isn't silent. (The tests wait less.)
var silenceMost = 20 * time.Second

func quicConfig() *quic.Config {
	return &quic.Config{
		HandshakeIdleTimeout:             5 * time.Second,
		MaxIdleTimeout:                   silenceMost,
		KeepAlivePeriod:                  silenceMost / 5,
		EnableDatagrams:                  true,
		EnableStreamResetPartialDelivery: true,
		RequireStreamCreditRelease:       true,
		// One stream has all that must arrive. The others are HTTP/3's own, and
		// room for what a browser may open to see whether it's answered
		MaxIncomingStreams:             8,
		MaxIncomingUniStreams:          8,
		MaxStreamReceiveWindow:         2 << 20,
		MaxConnectionReceiveWindow:     3 << 20,
		InitialStreamReceiveWindow:     512 << 10,
		InitialConnectionReceiveWindow: 768 << 10,
	}
}

// A webConnection is a connection over WebTransport.
type webConnection struct {
	*webtransport.Stream
	session *webtransport.Session
	end     func()
}

func (c *webConnection) CloseWrite() error        { return c.Stream.Close() }
func (c *webConnection) Context() context.Context { return c.session.Context() }

func (c *webConnection) Close() {
	c.session.CloseWithError(0, "")
	c.end()
}

func (c *webConnection) SendDatagram(datagram []byte) error {
	err := c.session.SendDatagram(datagram)
	if _, large := errors.AsType[*quic.DatagramTooLargeError](err); large {
		return errTooLarge
	}
	return err
}

func (c *webConnection) ReceiveDatagram(ctx context.Context) ([]byte, error) {
	return c.session.ReceiveDatagram(ctx)
}

// A Server is a hub that listens.
type Server struct {
	*Hub
	socket    *net.UDPConn
	transport *quic.Transport
	listener  *quic.EarlyListener
	web       *webtransport.Server
	names     []string // where others reach it
	served    sync.WaitGroup

	certificate atomic.Pointer[tls.Certificate]
	certified   atomic.Pointer[certifiedAs]

	mu        sync.Mutex
	strangers map[*quic.Conn]*time.Timer
	perHost   map[netip.Addr]int
}

// connectionKey is the QUIC connection's place in a request's context.
type connectionKey struct{}

type certifiedAs struct {
	hash  certificateHash
	since time.Time
}

// Listen starts a hub at an address and a port (0: any that's free). `names`, where
// there are any, are the addresses the invite says instead, each with its port.
func Listen(address string, names ...string) (*Server, error) {
	at, err := net.ResolveUDPAddr("udp", address)
	if err != nil {
		return nil, err
	}
	s := &Server{Hub: New(), names: names, strangers: map[*quic.Conn]*time.Timer{}, perHost: map[netip.Addr]int{}}
	for _, name := range names {
		if !goodAddress(name) {
			return nil, fmt.Errorf("%q isn't an address and a port", name)
		}
	}
	if err := s.Renew(); err != nil {
		return nil, err
	}
	if s.socket, err = net.ListenUDP("udp", at); err != nil {
		return nil, err
	}
	if len(names) == 0 {
		s.names, err = reachable(s.socket.LocalAddr().(*net.UDPAddr).AddrPort(), ownAddresses())
		if err != nil {
			s.socket.Close()
			return nil, err
		}
	}
	s.transport = &quic.Transport{Conn: s.socket, VerifySourceAddress: func(net.Addr) bool { return s.crowded() }}
	handler := http.NewServeMux()
	handler.HandleFunc(sessionPath, s.answer)
	s.web = &webtransport.Server{
		H3: &http3.Server{
			Handler:        handler,
			MaxHeaderBytes: 16 << 10,
			ConnContext: func(ctx context.Context, conn *quic.Conn) context.Context {
				return context.WithValue(ctx, connectionKey{}, conn)
			},
		},
		// A page of anybody's may try: what lets one join is the invite's key
		CheckOrigin: func(*http.Request) bool { return true },
	}
	encrypted := http3.ConfigureTLSConfig(&tls.Config{
		GetCertificate: func(*tls.ClientHelloInfo) (*tls.Certificate, error) { return s.certificate.Load(), nil },
	})
	if s.listener, err = s.transport.ListenEarly(encrypted, quicConfig()); err != nil {
		s.socket.Close()
		return nil, err
	}
	s.served.Go(s.accept)
	return s, nil
}

// Invite is what others need to join.
func (s *Server) Invite() string {
	i := invite{addresses: s.names, hash: s.certified.Load().hash, key: s.key}
	return i.String()
}

// Renew makes a new certificate, and so a new invite; the one before isn't good any
// more. Who's in the session stays.
func (s *Server) Renew() error {
	now := time.Now()
	certificate, hash, err := newCertificate(now)
	if err != nil {
		return err
	}
	s.certificate.Store(certificate)
	s.certified.Store(&certifiedAs{hash: hash, since: now})
	return nil
}

// Age is how old the certificate is. It's good for 12 days.
func (s *Server) Age() time.Duration { return time.Since(s.certified.Load().since) }

func (s *Server) accept() {
	for {
		conn, err := s.listener.Accept(context.Background())
		if err != nil {
			return
		}
		if !s.admit(conn) {
			conn.CloseWithError(quic.ApplicationErrorCode(http3.ErrCodeExcessiveLoad), "")
			continue
		}
		s.served.Go(func() { s.web.ServeQUICConn(conn) })
	}
}

func hostOf(conn *quic.Conn) netip.Addr {
	if at, good := conn.RemoteAddr().(*net.UDPAddr); good {
		return at.AddrPort().Addr().Unmap()
	}
	return netip.Addr{}
}

func (s *Server) crowded() bool {
	s.mu.Lock()
	defer s.mu.Unlock()
	return len(s.strangers) >= strangersTrusted
}

// admit counts a connection as a stranger's, if there's room, and gives it some time to
// join.
func (s *Server) admit(conn *quic.Conn) bool {
	host := hostOf(conn)
	s.mu.Lock()
	defer s.mu.Unlock()
	if len(s.strangers) >= strangersMost || s.perHost[host] >= strangersOfAddressMost {
		return false
	}
	s.perHost[host]++
	s.strangers[conn] = time.AfterFunc(strangerTimeMost, func() {
		conn.CloseWithError(quic.ApplicationErrorCode(http3.ErrCodeNoError), "")
	})
	context.AfterFunc(conn.Context(), func() { s.known(conn) })
	return true
}

// known takes a connection out of the strangers: it has joined, or is gone.
func (s *Server) known(conn *quic.Conn) {
	s.mu.Lock()
	defer s.mu.Unlock()
	timer := s.strangers[conn]
	if timer == nil {
		return
	}
	timer.Stop()
	delete(s.strangers, conn)
	if host := hostOf(conn); s.perHost[host] > 1 {
		s.perHost[host]--
	} else {
		delete(s.perHost, host)
	}
}

// End ends the session and stops listening.
func (s *Server) End() {
	s.Hub.End()
	s.listener.Close()
	s.web.Close()
	s.transport.Close()
	s.socket.Close()
	s.served.Wait()
}

// hashChecked has a client take one certificate only, whoever signed it and whatever
// name it has.
func hashChecked(hash certificateHash) *tls.Config {
	return &tls.Config{
		InsecureSkipVerify: true, // (the usual check, by authorities; ours is below)
		VerifyConnection: func(state tls.ConnectionState) error {
			if len(state.PeerCertificates) == 0 {
				return errOtherCertificate
			}
			if other := sha256.Sum256(state.PeerCertificates[0].Raw); subtle.ConstantTimeCompare(other[:], hash[:]) != 1 {
				return errOtherCertificate
			}
			return nil
		},
		NextProtos: []string{http3.NextProtoH3},
	}
}

// dial opens the connection to a hub at one address.
func dial(ctx context.Context, address string, hash certificateHash) (connection, error) {
	var socket *net.UDPConn
	var transport *quic.Transport
	end := func() {
		if transport != nil {
			transport.Close()
		}
		if socket != nil {
			socket.Close()
		}
	}
	web := webtransport.Transport{
		TLSClientConfig: hashChecked(hash),
		QUICConfig:      quicConfig(),
		DialAddr: func(ctx context.Context, address string, encrypted *tls.Config, config *quic.Config) (*quic.Conn, error) {
			found, err := resolve(ctx, address)
			if err != nil {
				return nil, err
			}
			for _, to := range found {
				end() // the one before's, if it didn't answer
				from := &net.UDPAddr{}
				if to.Addr().IsLoopback() { // nothing from outside has any business here
					from.IP = to.Addr().AsSlice()
				}
				if socket, err = net.ListenUDP("udp", from); err != nil {
					return nil, err
				}
				transport = &quic.Transport{Conn: socket}
				var conn *quic.Conn
				if conn, err = transport.DialEarly(ctx, net.UDPAddrFromAddrPort(to), encrypted, config); err == nil {
					return conn, nil
				}
			}
			return nil, err
		},
	}
	_, session, err := web.Dial(ctx, "https://"+address+sessionPath, nil)
	if err != nil {
		end()
		return nil, plain(err)
	}
	stream, err := session.OpenStreamSync(ctx)
	if err != nil {
		session.CloseWithError(0, "")
		end()
		return nil, plain(err)
	}
	return &webConnection{Stream: stream, session: session, end: end}, nil
}

// resolve is where a name or an address in words is.
func resolve(ctx context.Context, address string) ([]netip.AddrPort, error) {
	host, port, err := net.SplitHostPort(address)
	if err != nil {
		return nil, err
	}
	number, err := strconv.ParseUint(port, 10, 16)
	if err != nil {
		return nil, err
	}
	found, err := net.DefaultResolver.LookupNetIP(ctx, "ip", host)
	if err != nil {
		return nil, err
	}
	var all []netip.AddrPort
	for _, one := range found {
		all = append(all, netip.AddrPortFrom(one.Unmap(), uint16(number)))
	}
	return all, nil
}

// plain is an error of QUIC's in words for a player, where there are any.
func plain(err error) error {
	var idle *quic.IdleTimeoutError
	var handshake *quic.HandshakeTimeoutError
	var transport *quic.TransportError
	switch {
	case errors.Is(err, context.DeadlineExceeded) || errors.As(err, &idle) || errors.As(err, &handshake):
		return errors.New("nobody answers")
	case errors.As(err, &transport) && bytes.Contains([]byte(transport.Error()), []byte(errOtherCertificate.Error())):
		return errOtherCertificate
	}
	return err
}

// How long joining may take in all, and how long one address is tried before the next is as
// well
const (
	connectTimeMost = 14 * time.Second
	nextAddressTime = 300 * time.Millisecond
)

// connect opens a connection to a hub by the first of its addresses that answers.
func connect(ctx context.Context, to *invite) (connection, error) {
	type result struct {
		conn connection
		err  error
	}
	ctx, cancel := context.WithCancel(ctx)
	results := make(chan result, len(to.addresses))
	for n, address := range to.addresses {
		go func() {
			select {
			case <-time.After(time.Duration(n) * nextAddressTime):
			case <-ctx.Done():
				results <- result{err: ctx.Err()}
				return
			}
			conn, err := dial(ctx, address, to.hash)
			if err != nil {
				err = fmt.Errorf("%s: %w", address, err)
			}
			results <- result{conn, err}
		}()
	}
	var first result
	left := len(to.addresses)
	for ; left > 0 && first.conn == nil; left-- {
		if one := <-results; one.conn != nil || first.err == nil {
			first = one
		}
	}
	cancel()
	go func() { // those that came too late
		for ; left > 0; left-- {
			if one := <-results; one.conn != nil {
				one.conn.Close()
			}
		}
	}()
	return first.conn, first.err
}

// Host makes a session in this program: a hub that listens, and its first player and
// host. The session ends when that one leaves.
func Host(address, name string) (*Server, *Client, error) {
	if err := checkName(name); err != nil {
		return nil, nil, err
	}
	s, err := Listen(address)
	if err != nil {
		return nil, nil, err
	}
	client, err := s.joinOwner(name)
	if err != nil {
		s.End()
		return nil, nil, err
	}
	return s, client, nil
}

// Join joins the session of an invite.
func Join(text, name string) (*Client, error) {
	if err := checkName(name); err != nil {
		return nil, err
	}
	ctx, cancel := context.WithTimeout(context.Background(), connectTimeMost)
	defer cancel()
	conn, key, err := connectTo(ctx, text)
	if err != nil {
		return nil, err
	}
	return join(ctx, conn, key, name)
}

// Ask is the description of an invite's session, for one that isn't in it.
func Ask(text string) ([]byte, error) {
	ctx, cancel := context.WithTimeout(context.Background(), connectTimeMost)
	defer cancel()
	conn, key, err := connectTo(ctx, text)
	if err != nil {
		return nil, err
	}
	defer context.AfterFunc(ctx, conn.Close)()
	return askDescription(conn, key)
}

func connectTo(ctx context.Context, text string) (connection, [keySize]byte, error) {
	to, err := parseInvite(text)
	if err != nil {
		return nil, [keySize]byte{}, err
	}
	conn, err := connect(ctx, to)
	return conn, to.key, err
}

// answer is the hub's to somebody who opens a session over HTTP/3.
func (s *Server) answer(w http.ResponseWriter, r *http.Request) {
	session, err := s.web.Upgrade(w, r)
	if err != nil {
		w.WriteHeader(http.StatusBadRequest)
		return
	}
	ctx, cancel := context.WithTimeout(session.Context(), helloTimeMost)
	defer cancel()
	stream, err := session.AcceptStream(ctx)
	if err != nil {
		session.CloseWithError(0, "")
		return
	}
	conn := r.Context().Value(connectionKey{}).(*quic.Conn)
	// A connection is for one session. (Its place in the hub is gone with that.)
	end := func() { conn.CloseWithError(quic.ApplicationErrorCode(http3.ErrCodeNoError), "") }
	s.serve(&webConnection{Stream: stream, session: session, end: end}, false, func() { s.known(conn) })
}
