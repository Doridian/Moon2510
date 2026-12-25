// The hub as a program of its own: a session without a game around it. Whoever joins
// first is its host. It says the invite, and says it again when there's a new one: when a
// session is over, when a player has been put out, when the certificate is renewed.
package main

import (
	"context"
	"flag"
	"fmt"
	"os"
	"os/signal"
	"strings"
	"syscall"
	"time"

	"moon2510/hub"
)

func main() {
	listen := flag.String("listen", "127.0.0.1:2510", "the address and port to listen on")
	addresses := flag.String("address", "", "what the invite has instead: how others reach it, IP addresses, each with its port, commas between")
	players := flag.Int("players-of-address", 0, fmt.Sprintf(
		"how many players may come from one address, -1: any number (default %d, and any number from this machine)", hub.PlayersOfAddress))
	flag.Parse()
	if flag.NArg() > 0 {
		flag.Usage()
		os.Exit(2)
	}
	options := hub.Options{PlayersOfAddress: *players}
	if *addresses != "" {
		options.Addresses = strings.Split(*addresses, ",")
	}
	if err := run(*listen, options); err != nil {
		fmt.Fprintln(os.Stderr, "moon2510-hub:", err)
		os.Exit(1)
	}
}

func run(listen string, options hub.Options) error {
	server, err := hub.Listen(listen, options)
	if err != nil {
		return err
	}
	defer server.End()
	fmt.Println(server.Invite())
	ctx, stop := signal.NotifyContext(context.Background(), os.Interrupt, syscall.SIGTERM)
	defer stop()
	hourly := time.NewTicker(time.Hour)
	defer hourly.Stop()
	for {
		select {
		case <-ctx.Done():
			return nil
		case <-server.Changed():
			fmt.Println(server.Invite())
			continue
		case <-hourly.C:
		}
		// A certificate lasts 12 days: a new one while nobody plays, or at the last
		// moment. An invite that was given out before is no good after it
		if age := server.Age(); age > 11*24*time.Hour || age > 7*24*time.Hour && server.Players() == 0 {
			if err := server.Renew(); err != nil {
				return err
			}
		}
	}
}
