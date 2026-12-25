package hub

import (
	"encoding/base64"
	"errors"
	"fmt"
	"net"
	"net/netip"
	"net/url"
	"strconv"
	"strings"
)

// An invite is all that's needed to join: where the hub is, its certificate's hash, and
// the session's key. Its text is a link,
//
//	https://192.0.2.1:2510/moon2510#HASH.KEY
//
// so a page could take it as it is: what comes before the # is the address for
// WebTransport. The hash and the key are in base64url. Further addresses of the same
// hub follow them, after a comma each.
type invite struct {
	addresses []string // host:port
	hash      certificateHash
	key       [keySize]byte
}

const sessionPath = "/moon2510"

func (i *invite) String() string {
	encode := base64.RawURLEncoding.EncodeToString
	text := "https://" + i.addresses[0] + sessionPath + "#" + encode(i.hash[:]) + "." + encode(i.key[:])
	for _, address := range i.addresses[1:] {
		if len(text)+1+len(address) >= InviteMost {
			break
		}
		text += "," + address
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
	secrets, more, _ := strings.Cut(link.Fragment, ",")
	hash, key, _ := strings.Cut(secrets, ".")
	i := &invite{addresses: []string{link.Host}}
	if !decodeExactly(i.hash[:], hash) || !decodeExactly(i.key[:], key) {
		return nil, errInvite
	}
	if more != "" {
		i.addresses = append(i.addresses, strings.Split(more, ",")...)
	}
	for _, address := range i.addresses {
		if !goodAddress(address) {
			return nil, errInvite
		}
	}
	return i, nil
}

func decodeExactly(to []byte, text string) bool {
	bytes, err := base64.RawURLEncoding.Strict().DecodeString(text)
	return err == nil && copy(to, bytes) == len(to) && len(bytes) == len(to)
}

func goodAddress(address string) bool {
	host, port, err := net.SplitHostPort(address)
	number, wrong := strconv.ParseUint(port, 10, 16)
	return err == nil && host != "" && wrong == nil && number != 0 && !strings.ContainsAny(host, "/?#@, ")
}

// reachable is what an invite says for a hub that listens at an address: that one, or,
// where it's every address of this machine, those that others may reach it by. IPv4
// comes first, as more networks have it.
func reachable(listens netip.AddrPort, own []netip.Addr) ([]string, error) {
	if !listens.Addr().IsUnspecified() {
		return []string{listens.String()}, nil
	}
	var four, six []string
	for _, address := range own {
		address = address.Unmap()
		if !address.IsGlobalUnicast() {
			continue
		}
		text := netip.AddrPortFrom(address, listens.Port()).String()
		if address.Is4() {
			four = append(four, text)
		} else {
			six = append(six, text)
		}
	}
	found := append(four, six...)
	if len(found) == 0 {
		return nil, fmt.Errorf("this machine has no address that others could reach")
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
