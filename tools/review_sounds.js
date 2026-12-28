// The sounds in the review page (tools/review.html): read, made equally loud, drawn, and played side by side.
"use strict";
const Sounds = (() => {
    const RATE = 48000, TOP = 24000;
    let context, master, volume = .4, playing = null, asked = 0;
    const loaded = new Map();

    function start() {
        if (context) return;
        context = new AudioContext({ sampleRate: RATE });
        master = new GainNode(context, { gain: volume ** 2 });
        master.connect(context.destination);
    }

    // How loud a sound is to the ear: its power after the filters of ITU-R BS.1770, at 48000 a second
    function loudness(samples) {
        const stages = [[1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585],
                        [1, -2, 1, -1.99004745483398, 0.99007225036621]];
        let line = samples;
        for (const [b0, b1, b2, a1, a2] of stages) {
            const out = new Float32Array(line.length);
            let x1 = 0, x2 = 0, y1 = 0, y2 = 0;
            for (let i = 0; i < line.length; i++) {
                const x = line[i], y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
                out[i] = y; x2 = x1; x1 = x; y2 = y1; y1 = y;
            }
            line = out;
        }
        let sum = 0;
        for (const x of line) sum += x * x;
        return Math.sqrt(sum / line.length) + 1e-9;
    }

    // The versions of one sound, [{id, label, url}] with the original first: {id: {buffer, gain}}
    function load(files) {
        start();
        const key = files.map(f => f.url).join(" ");
        if (loaded.has(key)) return loaded.get(key);
        const made = (async () => {
            const all = {};
            await Promise.all(files.map(async f => {
                const answer = await fetch(f.url);
                if (!answer.ok) throw new Error(`The file of \u201c${f.label}\u201d could not be read.`);
                all[f.id] = { buffer: await context.decodeAudioData(await answer.arrayBuffer()) };
            }));
            // All as loud as the first; and if one of them had to be too loud for that, all quieter
            const list = Object.values(all), first = loudness(all[files[0].id].buffer.getChannelData(0));
            for (const one of list) {
                const samples = one.buffer.getChannelData(0);
                let peak = 0;
                for (const x of samples) peak = Math.max(peak, Math.abs(x));
                one.gain = first / loudness(samples);
                one.peak = peak * one.gain;
            }
            const most = Math.max(1, ...list.map(one => one.peak));
            for (const one of list) one.gain /= most;
            return all;
        })();
        loaded.set(key, made);
        made.catch(() => loaded.delete(key));
        if (loaded.size > 12) loaded.delete(loaded.keys().next().value);        // (a few at a time are kept)
        return made;
    }

    const seconds = all => Math.max(...Object.values(all).map(one => one.buffer.duration));

    // --- the pictures

    function transform(re, im) {
        const n = re.length;
        for (let i = 1, j = 0; i < n; i++) {
            let bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) { [re[i], re[j]] = [re[j], re[i]]; [im[i], im[j]] = [im[j], im[i]]; }
        }
        for (let size = 2; size <= n; size *= 2) {
            const angle = -2 * Math.PI / size;
            for (let start = 0; start < n; start += size)
                for (let k = 0; k < size / 2; k++) {
                    const c = Math.cos(angle * k), s = Math.sin(angle * k), a = start + k, b = a + size / 2;
                    const x = re[b] * c - im[b] * s, y = re[b] * s + im[b] * c;
                    re[b] = re[a] - x; im[b] = im[a] - y; re[a] += x; im[a] += y;
                }
        }
    }

    // From nothing (dark) by blue-green to the loudest (light)
    function colour(level) {
        const stops = [[11, 13, 15], [20, 50, 74], [30, 110, 120], [120, 180, 130], [250, 240, 190]];
        const at = Math.min(Math.max(level, 0), 0.9999) * (stops.length - 1), i = Math.floor(at), part = at - i;
        return stops[i].map((x, k) => x + (stops[i + 1][k] - x) * part);
    }

    // One version's tones over the time, of as many seconds as the longest has
    function draw(canvas, one, long) {
        const width = canvas.width = 480, height = canvas.height = 256, size = 1024;
        const pen = canvas.getContext("2d"), image = pen.createImageData(width, height);
        const samples = one.buffer.getChannelData(0), re = new Float64Array(size), im = new Float64Array(size);
        for (let x = 0; x < width; x++) {
            const middle = Math.round((x + 0.5) / width * long * RATE);
            for (let i = 0; i < size; i++) {
                const at = middle + i - size / 2;
                re[i] = (at >= 0 && at < samples.length ? samples[at] : 0) * (0.5 - 0.5 * Math.cos(2 * Math.PI * i / size)) * one.gain;
                im[i] = 0;
            }
            transform(re, im);
            for (let y = 0; y < height; y++) {
                const bin = Math.floor((height - 1 - y) / height * size / 2);
                const power = (re[bin] ** 2 + im[bin] ** 2) / (size / 4) ** 2;
                const [r, g, b] = middle > samples.length ? [11, 13, 15] : colour((10 * Math.log10(power + 1e-12) + 100) / 80);
                image.data.set([r, g, b, 255], (y * width + x) * 4);
            }
        }
        pen.putImageData(image, 0, 0);
    }

    // --- played

    function stop() {
        asked++;
        if (!playing) return;
        for (const one of Object.values(playing.voices)) { one.gain.gain.setTargetAtTime(0, context.currentTime, 0.004); one.source.stop(context.currentTime + 0.03); }
        playing = null;
        api.changed();
    }

    // All versions run at once, side by side, and only one is let through: so another can be heard at any moment
    async function play(files, heard, from, loop, repeat) {
        stop();
        const mine = asked;
        start();
        await context.resume();
        const all = await load(files);
        if (mine !== asked) return;
        const again = loop || repeat, pause = loop ? 0 : 0.5, longest = Math.max(...Object.values(all).map(one => one.buffer.length));
        const begin = context.currentTime + 0.03, voices = {};
        for (const id in all) {
            let buffer = all[id].buffer;
            if (again && pause) {       // one that isn't repeated in the game: a silence between, the same for all
                buffer = context.createBuffer(1, longest + pause * RATE, RATE);
                buffer.copyToChannel(all[id].buffer.getChannelData(0), 0);
            }
            const source = new AudioBufferSourceNode(context, { buffer, loop: again }), gain = new GainNode(context, { gain: id === heard ? all[id].gain : 0 });
            source.connect(gain).connect(master);
            source.start(begin, Math.min(from, buffer.duration - 0.001));
            voices[id] = { source, gain, level: all[id].gain };
        }
        const mark = playing = { voices, start: begin - from, again, length: again && !loop ? longest / RATE + pause : again ? 0 : longest / RATE, all };
        if (!again) Object.values(voices).reduce((a, b) => a.source.buffer.length >= b.source.buffer.length ? a : b).source.onended = () => { if (playing === mark) stop(); };
        api.changed();
    }

    function hear(id) {
        if (playing) for (const [other, one] of Object.entries(playing.voices)) one.gain.gain.setTargetAtTime(other === id ? one.level : 0, context.currentTime, 0.004);
    }

    // Where a version is while it plays, as a part of the longest one's time
    function place(id) {
        if (!playing) return null;
        const at = context.currentTime - playing.start, long = seconds(playing.all), now = playing.again ? at % (playing.length || playing.all[id].buffer.duration) : at;
        return now >= 0 && now <= long ? now / long : null;
    }

    const api = { load, draw, seconds, play, stop, hear, place, TOP, changed: () => {}, get playing() { return !!playing; },
                  set volume(to) { volume = to; master?.gain.setTargetAtTime(to ** 2, context.currentTime, 0.01); } };
    return api;
})();
