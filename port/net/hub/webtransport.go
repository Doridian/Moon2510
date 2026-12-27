package hub

import (
	"bytes"
	"context"
	"crypto/sha256"
	"crypto/subtle"
	"crypto/tls"
	"errors"
	"fmt"
	"io"
	"net"
	"net/http"
	"net/netip"
	"sync"
	"sync/atomic"
	"syscall"
	"time"

	"github.com/quic-go/quic-go"
	"github.com/quic-go/quic-go/http3"
	"github.com/quic-go/webtransport-go"
)

const (
	// Connections that haven't joined yet: of all, and of one address
	strangersMost          = 64
	strangersOfAddressMost = 8
	strangerTimeMost       = 10 * time.Second
	// Players from one address, where nothing else is said
	PlayersOfAddress = 4
)

// errOtherCertificate is what a client says of a hub that isn't the invite's.
var errOtherCertificate = errors.New("the hub's certificate isn't the invite's")

// Nothing heard for this long, and a connection is lost. The library's own threads
// answer, so a game that loads or stands still isn't silent. (The tests wait less.)
var silenceMost = 20 * time.Second

// How often a connection asks for a sign of life while nothing comes
const askEvery = time.Second

func quicConfig() *quic.Config {
	return &quic.Config{
		HandshakeIdleTimeout:             5 * time.Second,
		MaxIdleTimeout:                   silenceMost,
		KeepAlivePeriod:                  silenceMost / 5,
		EnableDatagrams:                  true,
		EnableStreamResetPartialDelivery: true,
		RequireStreamCreditRelease:       true,
		// One stream has all that must arrive, a second what can't wait. The others are
		// HTTP/3's own, and room for what a browser may open to see whether it's answered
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
	heard   func() uint64
	address netip.Addr
	end     func()
}

// newWebConnection takes a connection that stands. Until it's over, it asks the other
// side for a sign of life whenever nothing has come for askEvery. QUIC does that too,
// but waits twice as long after each try: in a break of 14 seconds its next one can come
// when both sides have given up (silenceMost).
func newWebConnection(c webConnection, conn *quic.Conn) *webConnection {
	c.heard = func() uint64 { return conn.ConnectionStats().PacketsReceived }
	go func() {
		every := time.NewTicker(askEvery)
		defer every.Stop()
		var before uint64
		for {
			select {
			case <-c.session.Context().Done():
				return
			case <-every.C:
			}
			heard := c.heard()
			// (without a receiver's number: nobody takes it for a message)
			if heard == before && c.session.SendDatagram([]byte{0}) != nil {
				return
			}
			before = heard
		}
	}()
	return &c
}

func (c *webConnection) CloseWrite() error        { return c.Stream.Close() }
func (c *webConnection) Context() context.Context { return c.session.Context() }

func (c *webConnection) Heard() uint64 { return c.heard() }

func (c *webConnection) Address() netip.Addr {
	return c.address
}

func (c *webConnection) OpenControl(ctx context.Context) (io.Writer, error) {
	return c.session.OpenStreamSync(ctx)
}

func (c *webConnection) AcceptControl(ctx context.Context) (io.Reader, error) {
	return c.session.AcceptStream(ctx)
}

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
	addresses []netip.AddrPort // where others reach it
	served    sync.WaitGroup
	// Players on the hub's own machine count as those of any other address
	loopbackCounts bool

	certificate atomic.Pointer[tls.Certificate]
	certified   atomic.Pointer[certifiedAs]

	mu        sync.Mutex
	strangers map[*stranger]bool
	perHost   map[netip.Addr]int
}

// A stranger is a connection from its first packet that has shown its address to be its
// own, until it joins or is gone.
type stranger struct {
	from  netip.Addr // as it's counted, wherever it moves to later
	timer *time.Timer
}

// The places of a stranger and its QUIC connection in a request's context.
type (
	strangerKey   struct{}
	connectionKey struct{}
)

// Options are a hub's settings; the zero value is good.
type Options struct {
	// The addresses the invite says instead of the hub's own: how others reach it
	Addresses []string
	// How many players may come from one address: -1 is any number; 0 is
	// PlayersOfAddress, but any number from the hub's own machine
	PlayersOfAddress int
}

type certifiedAs struct {
	hash  certificateHash
	since time.Time
}

// Listen starts a hub at an address and a port (0: any that's free).
func Listen(address string, options Options) (*Server, error) {
	at, err := net.ResolveUDPAddr("udp", address)
	if err != nil {
		return nil, err
	}
	s := &Server{strangers: map[*stranger]bool{}, perHost: map[netip.Addr]int{}}
	if len(options.Addresses) > addressesMost {
		return nil, fmt.Errorf("an invite has %d addresses at most", addressesMost)
	}
	for _, text := range options.Addresses {
		one, err := parseAddress(text)
		if err != nil {
			return nil, err
		}
		s.addresses = append(s.addresses, one)
	}
	if err := s.certify(); err != nil {
		return nil, err
	}
	if s.socket, err = net.ListenUDP("udp", at); err != nil {
		return nil, sayTaken(err)
	}
	if len(s.addresses) == 0 {
		s.addresses, err = reachable(s.socket.LocalAddr().(*net.UDPAddr).AddrPort(), ownAddresses())
		if err != nil {
			s.socket.Close()
			return nil, err
		}
	}
	s.transport = &quic.Transport{
		Conn: s.socket,
		// Everybody shows first that they are where they say: nothing is kept for a
		// packet that anyone may have forged
		VerifySourceAddress: func(net.Addr) bool { return true },
		ConnContext:         s.admit,
	}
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
	s.Hub = New()
	s.Hub.mu.Lock()
	s.invite, s.loopbackCounts = s.inviteWith, options.PlayersOfAddress != 0
	switch {
	case options.PlayersOfAddress == 0:
		s.playersOfAddress = PlayersOfAddress
	case options.PlayersOfAddress > 0:
		s.playersOfAddress = options.PlayersOfAddress
	}
	s.Hub.mu.Unlock()
	s.served.Go(s.accept)
	return s, nil
}

// inviteWith is the invite with a key of the hub's.
func (s *Server) inviteWith(key [keySize]byte) string {
	i := invite{addresses: s.addresses, hash: s.certified.Load().hash, key: key}
	return i.String()
}

// Renew makes a new certificate and a new key, and so a new invite; those before aren't
// good any more. Who's in the session stays.
func (s *Server) Renew() error {
	s.Hub.mu.Lock()
	defer s.Hub.mu.Unlock()
	if err := s.certify(); err != nil {
		return err
	}
	s.newKey()
	return nil
}

func (s *Server) certify() error {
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
		s.limit(conn)
		s.served.Go(func() { s.web.ServeQUICConn(conn) })
	}
}

// countedAs is what connections are counted by: an IPv4 address, or the 64 bits of an
// IPv6 address that are one network's, whose devices choose the rest.
func countedAs(address net.Addr) netip.Addr {
	at, good := address.(*net.UDPAddr)
	if !good {
		return netip.Addr{}
	}
	ip := at.AddrPort().Addr().Unmap().WithZone("")
	if ip.Is6() && !ip.IsLoopback() {
		network, _ := ip.Prefix(64) // (never fails: it has more bits)
		return network.Addr()
	}
	return ip
}

var errCrowded = errors.New("too many connections that haven't joined")

// admit counts a new connection as a stranger, if there's room: before anything is
// kept for it, and until `ctx` ends, which it does with the connection.
func (s *Server) admit(ctx context.Context, info *quic.ClientInfo) (context.Context, error) {
	one := &stranger{from: countedAs(info.RemoteAddr)}
	s.mu.Lock()
	defer s.mu.Unlock()
	if len(s.strangers) >= strangersMost || s.perHost[one.from] >= strangersOfAddressMost {
		return nil, errCrowded
	}
	s.strangers[one] = true
	s.perHost[one.from]++
	context.AfterFunc(ctx, func() { s.known(one) })
	return context.WithValue(ctx, strangerKey{}, one), nil
}

func strangerOf(conn *quic.Conn) *stranger { return conn.Context().Value(strangerKey{}).(*stranger) }

// limit gives a stranger's connection some time to join. (Until its handshake is done
// QUIC's own limit counts, 10 seconds.)
func (s *Server) limit(conn *quic.Conn) {
	one := strangerOf(conn)
	s.mu.Lock()
	defer s.mu.Unlock()
	if s.strangers[one] {
		one.timer = time.AfterFunc(strangerTimeMost, func() {
			conn.CloseWithError(quic.ApplicationErrorCode(http3.ErrCodeNoError), "")
		})
	}
}

// known takes a connection out of the strangers: it has joined, or is gone.
func (s *Server) known(one *stranger) {
	s.mu.Lock()
	defer s.mu.Unlock()
	if !s.strangers[one] {
		return
	}
	if one.timer != nil {
		one.timer.Stop()
	}
	delete(s.strangers, one)
	if s.perHost[one.from] > 1 {
		s.perHost[one.from]--
	} else {
		delete(s.perHost, one.from)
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

// sayTaken gives a port that's taken the same words on Windows as elsewhere: there they
// are the system's, in the user's language.
func sayTaken(err error) error {
	const wsaAddressInUse = syscall.Errno(10048)
	if errors.Is(err, wsaAddressInUse) {
		return fmt.Errorf("address already in use: %w", err)
	}
	return err
}

// dial opens the connection to a hub at one address.
func dial(ctx context.Context, address string, hash certificateHash) (connection, error) {
	to, err := parseAddress(address)
	if err != nil {
		return nil, err
	}
	from := &net.UDPAddr{}
	if to.Addr().IsLoopback() { // nothing from outside has any business here
		from.IP = to.Addr().AsSlice()
	}
	socket, err := net.ListenUDP("udp", from)
	if err != nil {
		return nil, err
	}
	transport := &quic.Transport{Conn: socket}
	end := func() {
		transport.Close()
		socket.Close()
	}
	var conn *quic.Conn
	web := webtransport.Transport{
		TLSClientConfig: hashChecked(hash),
		QUICConfig:      quicConfig(),
		DialAddr: func(ctx context.Context, _ string, encrypted *tls.Config, config *quic.Config) (_ *quic.Conn, err error) {
			conn, err = transport.DialEarly(ctx, net.UDPAddrFromAddrPort(to), encrypted, config)
			return conn, err
		},
	}
	_, session, err := web.Dial(ctx, "https://"+to.String()+sessionPath, nil)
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
	return newWebConnection(webConnection{Stream: stream, session: session, end: end}, conn), nil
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
			conn, err := dial(ctx, address.String(), to.hash)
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
	s, err := Listen(address, Options{})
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
	one := strangerOf(conn)
	from := one.from
	if from.IsLoopback() && !s.loopbackCounts {
		from = netip.Addr{}
	}
	s.serve(newWebConnection(webConnection{Stream: stream, session: session, address: from, end: end}, conn),
		false, func() { s.known(one) })
}
