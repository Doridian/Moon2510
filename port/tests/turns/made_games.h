// The made games, each named after the mend that it goes wrong without, every time
// (src/turnqueue.cpp, src/turns.cpp): what happens when, in milliseconds. A
// turn is 250 of them; machine 0 decides first, then 1 when it leaves.

// 2 takes over, as 1 leaves soon after 0. It stands before a turn that hasn't
// come to it, 3 before a later one, and 4 has both. 3 asks for its own once, and
// the answer is lost. The turns are too long to be sent again of themselves
{"asked", 5, 20, {
    {1210, "cut", 0, link_for(2, 3250)},
    {1520, "cut", 0, link_for(3, 3800)},
    {4190, "leave", 0, 0},
    {4310, "leave", 1, 0},
    {4640, "cut", 2, link_for(3, 860)},
    {1000, "big order", 4, 600}, {1250, "big order", 4, 600}, {1500, "big order", 4, 600},
    {1750, "big order", 4, 600}, {2000, "big order", 4, 600}, {2250, "big order", 4, 600},
    {9000, "order", 4, 1},
    {9100, "order", 3, 2}}},

// 1 hangs for good in a pause, which ends then: it's put out in time
{"waited", 3, 20, {
    {1000, "pause order", 0, 0},
    {1100, "stall", 1, 10000000},
    {4000, "go on", 0, 0},
    {5000, "order", 2, 1}}},

// The last other one leaves in a pause that began just as the game waited for it
{"alone", 2, 20, {
    {1000, "stall", 1, 60000},
    {9600, "pause order", 0, 0},
    {14000, "leave", 1, 0},
    {16000, "go on", 0, 0},
    {17000, "order", 0, 1}}},

// The takeover ends since 2 leaves as well. Later 3 leaves in a pause, which goes on
{"over", 5, 20, {
    {1000, "stall", 2, 3000},
    {1100, "leave", 0, 0},
    {1500, "leave", 2, 0},
    {4000, "pause order", 1, 0},
    {6000, "stands", -1, 0},
    {6100, "leave", 3, 0},
    {8000, "stood", -1, 0},
    {9000, "go on", -1, 0},
    {10000, "order", 4, 1}}},

// 1, whose ticks come a little after 2's, takes over a moment before it
// carries a turn out that 2 has already
{"own", 3, 5, {
    {0, "cut", 0, link_for(1, 30)},
    {1000, "order", 2, 1},
    {1180, "leave", 0, 0},
    {5000, "order", 2, 2}}},

// 0's turn with 2's order comes to 1, not to 2, and 0 leaves: 2 tells 1 of the
// order as of one that waits
{"twice", 3, 20, {
    {1000, "cut", 0, link_for(2, 5000)},
    {1010, "order", 2, 1},
    {1800, "leave", 0, 0},
    {5000, "order", 2, 2}}},

// 2 gives three orders at once, which go under one number, and 1 counts three
// as it takes over: 2's next ones have numbers that were
{"numbers", 4, 20, {
    {1000, "cut", 2, link_for(0, 5000)},
    {1010, "order", 2, 1},
    {1011, "order", 2, 2},
    {1012, "order", 2, 3},
    {1800, "leave", 0, 0},
    {4000, "order", 2, 4},
    {4500, "order", 2, 5},
    {7000, "leave", 1, 0},
    {9000, "order", 2, 6}}},

// A long turn is lost on the way to 2, again when it asks for it, and then what it
// asks. It stands before that turn, with nothing left of those before, when 0
// leaves, and 1 as well before it has taken over
{"stands", 4, 20, {
    {1000, "big order", 3, 700},
    {1390, "cut", 0, link_for(2, 1200)},
    {3320, "cut", 2, link_for(0, 20000)},
    {4060, "leave", 0, 0},
    {4230, "leave", 1, 0},
    {8000, "order", 2, 2}}},

// 3 tells 1, which takes over, of a turn with an order that 2 never gave
{"again", 4, 20, {
    {0, "lies", 3, 0},
    {2000, "leave", 0, 0}}},
