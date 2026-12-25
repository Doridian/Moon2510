package hub

import (
	"encoding/base64"
	"errors"
	"fmt"
	"net"
	"net/netip"
	"net/url"
	"strings"
)

// An invite is all that's needed to join: where the hub is, its certificate's hash, and
// the session's key. Its text is a link,
//
//	https://192.0.2.1:2510/moon2510#HASH.KEY
//
// so a page could take it as it is: what comes before the # is the address for
// WebTransport. The hash and the key are in base64url. Further addresses of the same
// hub follow them, after a comma each. An address is an IP address and a port, never a
// name: joining asks nobody else.
type invite struct {
	addresses []netip.AddrPort
	hash      certificateHash
	key       [keySize]byte
}

const (
	sessionPath   = "/moon2510"
	addressesMost = 8
)

func (i *invite) String() string {
	encode := base64.RawURLEncoding.EncodeToString
	text := "https://" + i.addresses[0].String() + sessionPath + "#" + encode(i.hash[:]) + "." + encode(i.key[:])
	for _, address := range i.addresses[1:] {
		text += "," + address.String()
	}
	return text
}

var errInvite = errors.New("that's no invite")

func parseInvite(text string) (*invite, error) {
	text = strings.TrimSpace(text)
	if len(text) > InviteMost {
		return nil, errInvite
	}
	link, err := url.Parse(text)
	if err != nil || link.Scheme != "https" || link.Path != sessionPath || link.User != nil || link.RawQuery != "" {
		return nil, errInvite // (not err: it has the text, key and all)
	}
	secrets, more, further := strings.Cut(link.Fragment, ",")
	hash, key, _ := strings.Cut(secrets, ".")
	i := &invite{}
	if !decodeExactly(i.hash[:], hash) || !decodeExactly(i.key[:], key) {
		return nil, errInvite
	}
	texts := []string{link.Host}
	if further {
		texts = append(texts, strings.Split(more, ",")...)
	}
	if len(texts) > addressesMost {
		return nil, errInvite
	}
	for _, text := range texts {
		address, err := parseAddress(text)
		if err != nil {
			return nil, errInvite
		}
		i.addresses = append(i.addresses, address)
	}
	return i, nil
}

func decodeExactly(to []byte, text string) bool {
	bytes, err := base64.RawURLEncoding.Strict().DecodeString(text)
	return err == nil && copy(to, bytes) == len(to) && len(bytes) == len(to)
}

var broadcast = netip.AddrFrom4([4]byte{255, 255, 255, 255})

// parseAddress reads an IP address and a port that a hub can be at.
func parseAddress(text string) (netip.AddrPort, error) {
	address, err := netip.ParseAddrPort(text)
	ip := address.Addr().Unmap()
	if err != nil || address.Port() == 0 || ip.Zone() != "" || ip.IsUnspecified() || ip.IsMulticast() || ip == broadcast {
		return netip.AddrPort{}, fmt.Errorf("%q isn't an IP address and a port that others could reach", text)
	}
	return netip.AddrPortFrom(ip, address.Port()), nil
}

// reachable is what an invite says for a hub that listens at an address: that one, or,
// where it's every address of this machine, those that others may reach it by. IPv4
// comes first, as more networks have it.
func reachable(listens netip.AddrPort, own []netip.Addr) ([]netip.AddrPort, error) {
	if !listens.Addr().IsUnspecified() {
		return []netip.AddrPort{listens}, nil
	}
	var four, six []netip.AddrPort
	for _, address := range own {
		address = address.Unmap()
		if !address.IsGlobalUnicast() {
			continue
		}
		if at := netip.AddrPortFrom(address, listens.Port()); address.Is4() {
			four = append(four, at)
		} else {
			six = append(six, at)
		}
	}
	// (as many as an invite may have, and room for IPv6 where a machine has a lot)
	four = four[:min(len(four), max(addressesMost-len(six), addressesMost-2))]
	six = six[:min(len(six), addressesMost-len(four))]
	found := append(four, six...)
	if len(found) == 0 {
		return nil, errors.New("this machine has no address that others could reach")
	}
	return found, nil
}

func ownAddresses() (own []netip.Addr) {
	found, err := net.InterfaceAddrs()
	if err != nil {
		return nil
	}
	for _, one := range found {
		if prefix, err := netip.ParsePrefix(one.String()); err == nil {
			own = append(own, prefix.Addr())
		}
	}
	return own
}
