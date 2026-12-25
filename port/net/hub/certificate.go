package hub

import (
	"crypto/ecdsa"
	"crypto/elliptic"
	"crypto/rand"
	"crypto/sha256"
	"crypto/tls"
	"crypto/x509"
	"crypto/x509/pkix"
	"math/big"
	"time"
)

// A browser takes a certificate by its hash alone if it's an X.509v3 one, its key is
// ECDSA on P-256 (RSA isn't allowed), the time is within its validity, and that is at
// most 14 days long (W3C WebTransport, "Custom Certificate Requirements").
const (
	certificateBefore = 24 * time.Hour // for clocks that are behind
	certificateAfter  = 12 * 24 * time.Hour
)

type certificateHash [sha256.Size]byte

// newCertificate makes a key of its own and signs a certificate with it.
func newCertificate(now time.Time) (*tls.Certificate, certificateHash, error) {
	key, err := ecdsa.GenerateKey(elliptic.P256(), rand.Reader)
	if err != nil {
		return nil, certificateHash{}, err
	}
	serial, err := rand.Int(rand.Reader, new(big.Int).Lsh(big.NewInt(1), 127))
	if err != nil {
		return nil, certificateHash{}, err
	}
	about := &x509.Certificate{
		SerialNumber: serial,
		Subject:      pkix.Name{CommonName: "Moon2510"},
		NotBefore:    now.Add(-certificateBefore),
		NotAfter:     now.Add(certificateAfter),
		KeyUsage:     x509.KeyUsageDigitalSignature,
		ExtKeyUsage:  []x509.ExtKeyUsage{x509.ExtKeyUsageServerAuth},
	}
	der, err := x509.CreateCertificate(rand.Reader, about, about, &key.PublicKey, key)
	if err != nil {
		return nil, certificateHash{}, err
	}
	return &tls.Certificate{Certificate: [][]byte{der}, PrivateKey: key}, sha256.Sum256(der), nil
}
