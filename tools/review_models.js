// The models of the review page (tools/review.html), drawn with WebGL 2 as the game draws them
// (port/render/shaders/model.vert, src/meshdraw.cpp): lit at each corner, faces from behind left out, what's
// partly clear last. All that's seen at once goes on one canvas behind the page's panes, by one camera.
//
// Axes: z is up and y is as tools/msh.py obj writes it, the mesh's own negated, which makes them right-handed.
"use strict";
const Models = (() => {
const GAME_TILT = 44.44, DISTANCE = 10.3;               // the game's camera at its usual height, in tiles
const NOON = { ambient: [.35, .35, .35], sun: [.75, .75, .6], from: [-.397, .695, .6], ground: 1 };     // src/screendraw.cpp, src/scenelight.cpp
const NIGHT = { ambient: [.05, .05, .05], sun: [.25, .25, .25], from: [0, -.757, .653], ground: .3 };
const LEVELS = 0xff, FACES_CAMERA = 0x100, ROTOR = 0x400, OPENS = 0x800;        // src/meshflags.h
const TICKS = 20;                                       // of the game in a second
const FAR_OFF = .04, STEP = .025;                       // the mirror check: how far is too far, and between two places looked at
const KEPT = 8;                                         // models in memory

const camera = { turn: 45, tilt: GAME_TILT, zoom: 1, x: 0, y: 0, z: 0 };
const set = { state: 0, hideGround: false, wires: false, plain: false, mirror: false, night: false, frame: null, playing: false };
const loaded = new Map();                               // name -> the model, or what it's waited for by
let canvas, gl, solid, lines, dots, white, player = 0, failed = "";

// --- numbers: a matrix is 16, its rows the axes and the place, as the game has them ----------------------------

const ONE = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1];
const times = (p, c) => { const out = new Array(16); for (let i = 0; i < 4; i++) for (let j = 0; j < 4; j++) out[4 * i + j] = p[4 * i] * c[j] + p[4 * i + 1] * c[4 + j] + p[4 * i + 2] * c[8 + j] + p[4 * i + 3] * c[12 + j]; return out; };
const put = (m, x, y, z) => [x * m[0] + y * m[4] + z * m[8] + m[12], x * m[1] + y * m[5] + z * m[9] + m[13], x * m[2] + y * m[6] + z * m[10] + m[14]];
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const less = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const moved = (x, y, z) => [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, x, y, z, 1];

function eye_axes(c = camera) {
    const a = c.turn * Math.PI / 180, b = c.tilt * Math.PI / 180;
    const back = [Math.cos(a) * Math.cos(b), Math.sin(a) * Math.cos(b), Math.sin(b)], right = [-Math.sin(a), Math.cos(a), 0];
    return { back, right, up: cross(back, right), eye: [c.x + back[0] * DISTANCE, c.y + back[1] * DISTANCE, c.z + back[2] * DISTANCE] };
}

// Which frame an animation of a model is at. They go round, each on its own; but where a building comes out of the
// ground, the second opens the site, then the third puts the building up, and both stay as they ended
function clock(model, animation, frame) {
    const [, site, up] = model.frames, long = model.frames[animation];
    if (!long) return 0;
    if (model.is_built && animation === 1) return Math.min(frame, site - 1);
    if (model.is_built && animation === 2) return Math.min(Math.max(frame - site, 0), up - 1);
    return frame % long;
}

// Where each part is at a frame (GeometryMesh::draw, src/meshdraw.cpp)
function places(model, frame, c = camera) {
    const at = i => clock(model, i, frame), key = (keys, size, i) => keys.length ? keys.subarray(Math.min(i, keys.length / size - 1) * size, (Math.min(i, keys.length / size - 1) + 1) * size) : null;
    let now = ONE;
    const over = [], first = key(model.nodes[0].moves, 3, at(1));
    if (first) now = moved(...first);
    return model.nodes.map(node => {
        for (let n = node.flags & LEVELS; n; n--) now = over.pop() ?? ONE;
        if (node.flags & OPENS) {
            over.push(now);
            const f = at(node.animation);
            if (node.flags & FACES_CAMERA) {
                const { back, right, up } = eye_axes(c), way = v => [v[0], -v[1], v[2], 0], x = way(back), y = way(right).map(n => -n), z = way(up);
                const here = put(now, ...node.place);
                now = [...x, ...y, ...z, ...here, 1];
            } else {
                now = times(moved(...(key(node.moves, 3, f) ?? node.place)), now);
                if (node.flags & ROTOR && frame) { const a = frame * Math.PI / 32, s = Math.sin(a), k = Math.cos(a); now = times([k, s, 0, 0, -s, k, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1], now); }
                const turn = key(node.turns, 16, f), scale = key(node.scales, 3, f);
                if (turn) now = times(turn, now);
                if (scale) now = times([scale[0], 0, 0, 0, 0, scale[1], 0, 0, 0, 0, scale[2], 0, 0, 0, 0, 1], now);
            }
        }
        return now;
    });
}

// --- the card ---------------------------------------------------------------------------------------------------

const VIEW = `
uniform vec3 eye, right, up, back; uniform vec2 scale; uniform float nearer;
vec4 seen(vec3 p) {
    vec3 q = p - eye; float away = -dot(q, back);
    const float NEAR = .5, FAR = 60.;
    return vec4(scale.x * dot(q, right), scale.y * dot(q, up), ((FAR + NEAR) * away - 2. * FAR * NEAR) / (FAR - NEAR) - nearer * away, away);
}`;
const SOLID = [`#version 300 es
layout(location = 0) in vec3 place; layout(location = 1) in vec3 normal; layout(location = 2) in vec2 at;
uniform mat4 node; uniform vec3 ambient, sun, sun_from; uniform bool unlit; uniform float moved;
out vec3 light; out vec2 there;${VIEW}
void main() {
    vec3 p = (node * vec4(place, 1.)).xyz;
    light = unlit ? vec3(1.) : clamp(ambient + sun * max(dot(normalize(mat3(node) * normal), sun_from), 0.), 0., 1.);
    there = vec2(at.x + moved, at.y);
    gl_Position = seen(vec3(p.x, -p.y, p.z));
}`, `#version 300 es
precision highp float;
uniform sampler2D picture; uniform bool plain, clear; uniform vec3 colour;
in vec3 light; in vec2 there; out vec4 drawn;
void main() {
    if (plain) { drawn = gl_FrontFacing ? vec4(colour * light, 1.) : vec4(.85, .1, .55, 1.); return; }
    vec4 c = texture(picture, there);
    drawn = vec4(c.rgb * light, clear ? c.a : 1.);
}`];
const LINES = [`#version 300 es
layout(location = 0) in vec3 place; uniform mat4 node; uniform float dot_size;${VIEW}
void main() { vec3 p = (node * vec4(place, 1.)).xyz; gl_Position = seen(vec3(p.x, -p.y, p.z)); gl_PointSize = dot_size; }`, `#version 300 es
precision highp float; uniform vec4 colour; out vec4 drawn; void main() { drawn = colour; }`];

function program(sources) {
    const made = gl.createProgram();
    sources.forEach((text, i) => {
        const shader = gl.createShader(i ? gl.FRAGMENT_SHADER : gl.VERTEX_SHADER);
        gl.shaderSource(shader, text); gl.compileShader(shader);
        if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) throw Error(gl.getShaderInfoLog(shader));
        gl.attachShader(made, shader);
    });
    gl.linkProgram(made);
    if (!gl.getProgramParameter(made, gl.LINK_STATUS)) throw Error(gl.getProgramInfoLog(made));
    const at = { program: made };
    for (let i = gl.getProgramParameter(made, gl.ACTIVE_UNIFORMS); i--;) { const { name } = gl.getActiveUniform(made, i); at[name] = gl.getUniformLocation(made, name); }
    return at;
}

function start() {
    if (canvas) return;
    canvas = document.createElement("canvas");
    canvas.id = "models";
    canvas.addEventListener("webglcontextlost", event => { event.preventDefault(); loaded.clear(); });
    canvas.addEventListener("webglcontextrestored", () => { ready(); api.changed(); });
    ready();
}

function ready() {
    gl = canvas.getContext("webgl2", { antialias: true, alpha: true, premultipliedAlpha: false });
    if (!gl) { failed = "This browser can't show models: it has no WebGL 2, or it is switched off."; return; }
    solid = program(SOLID); lines = program(LINES);
    white = gl.createTexture();
    gl.bindTexture(gl.TEXTURE_2D, white);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, 1, 1, 0, gl.RGBA, gl.UNSIGNED_BYTE, new Uint8Array([150, 155, 160, 255]));
    dots = gl.createBuffer();
}

// --- a model ------------------------------------------------------------------------------------------------------

function numbers(text, kind) { const bytes = Uint8Array.from(atob(text), c => c.charCodeAt(0)); return new kind(bytes.buffer); }

function load(name, stamp) {
    let model = loaded.get(name);
    if (model?.stamp === stamp) { loaded.delete(name); loaded.set(name, model); return model; }     // (used last)
    if (model) forget(name);
    model = { name, stamp, nodes: [], ready: null };
    loaded.set(name, model);
    model.ready = (async () => {
        const answer = await fetch(`/model/${encodeURIComponent(name)}?${stamp}`);
        if (!answer.ok) throw Error("This model can't be read");
        const got = await answer.json();
        model.frames = got.frames; model.cells = got.cells; model.textures = got.textures;
        model.nodes = got.nodes.map(n => {
            const node = { ...n, place: numbers(n.place, Float32Array), corners: numbers(n.corners, Float32Array), moves: numbers(n.moves, Float32Array),
                           scales: numbers(n.scales, Float32Array), turns: numbers(n.turns, Float32Array) }, faces = numbers(n.faces, Uint16Array);
            node.faces = new Uint16Array(faces.length / 4 * 3);
            for (let i = 0; i < faces.length / 4; i++) node.faces.set(faces.subarray(4 * i, 4 * i + 3), 3 * i);
            return node;
        });
        model.corners = model.nodes.reduce((n, node) => n + node.corners.length / 8, 0);
        model.triangles = model.nodes.reduce((n, node) => n + node.faces.length / 3, 0);
        model.length = Math.max(...model.frames, model.nodes.some(n => n.flags & ROTOR) ? 64 : 1);
        for (const node of model.nodes) to_card(node);
        model.pictures = new Map();
        // As it stands: at the first frame; if there's little of it then, at the last, or in the middle for a hall that
        // unfolds and folds up again
        const top = frame => box(model, frame, true).to[2];
        model.is_built = model.length > 1 && top(0) < .05;
        if (model.is_built) { model.length = Math.max(model.length, model.frames[1] + model.frames[2]); model.shape = null; }
        const last = model.length - 1, tops = [0, .25, .5, .75, 1].map(part => top(Math.round(last * part))), most = Math.max(...tops);
        model.rest = !last || tops[0] > most * .4 ? 0 : tops[4] > most * .8 ? last : Math.round(last / 2);
        model.box = box(model, model.rest);
        model.done = true;
    })();
    model.ready.catch(() => { model.wrong = "This model can't be read"; }).then(() => api.changed());
    // (those that are seen are asked for all the time, so what's dropped here isn't seen)
    for (const [other, one] of loaded) if (loaded.size > KEPT && one.done && other !== name) forget(other);
    return model;
}

function forget(name) {
    const model = loaded.get(name);
    loaded.delete(name);
    for (const node of model.nodes) if (node.array) { gl.deleteVertexArray(node.array); gl.deleteVertexArray(node.line_array); for (const b of node.buffers) gl.deleteBuffer(b); }
    for (const one of model.pictures?.values() ?? []) if (one.texture) gl.deleteTexture(one.texture);
}

function to_card(node) {
    const buffer = (kind, data) => { const b = gl.createBuffer(); gl.bindBuffer(kind, b); gl.bufferData(kind, data, gl.STATIC_DRAW); return b; };
    node.array = gl.createVertexArray();
    gl.bindVertexArray(node.array);
    const corners = buffer(gl.ARRAY_BUFFER, node.corners);
    [3, 3, 2].forEach((n, i) => { gl.enableVertexAttribArray(i); gl.vertexAttribPointer(i, n, gl.FLOAT, false, 32, [0, 12, 24][i]); });
    const faces = buffer(gl.ELEMENT_ARRAY_BUFFER, node.faces), seen = new Set(), edges = [];
    for (let i = 0; i < node.faces.length; i += 3) for (let k = 0; k < 3; k++) {
        const a = node.faces[i + k], b = node.faces[i + (k + 1) % 3], key = Math.min(a, b) * 65536 + Math.max(a, b);
        if (!seen.has(key)) { seen.add(key); edges.push(a, b); }
    }
    node.line_array = gl.createVertexArray();
    gl.bindVertexArray(node.line_array);
    gl.bindBuffer(gl.ARRAY_BUFFER, corners);
    gl.enableVertexAttribArray(0); gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 32, 0);
    node.edges = edges.length;
    node.buffers = [corners, faces, buffer(gl.ELEMENT_ARRAY_BUFFER, new Uint16Array(edges))];
    gl.bindVertexArray(null);
}

function image_number(about, state) {
    // The high bits of damage select the image (Texture::image in src/mesh.h).
    // A two-image hull changes halfway through the four steps on the page.
    return (about.players ? player * about.states : 0) + Math.floor(state * about.states / 4);
}

function texture_shift(about, time) {
    return about.quarters ? (time >> 3 & 3) * .25 : about.moves ? (time & 63) / 64 : 0;
}

// The image of a texture that's shown now, or what's there until it has come
function picture(model, texture, state) {
    const about = model.textures[texture], number = image_number(about, state);
    if (!about.images) return white;
    const key = texture + " " + number;
    let one = model.pictures.get(key);
    if (!one) {
        model.pictures.set(key, one = {});
        one.ready = (async () => {
            const answer = await fetch(`/texture/${encodeURIComponent(model.name)}?texture=${encodeURIComponent(texture)}&image=${number}&${model.stamp}`);
            if (!answer.ok) return;
            const image = await createImageBitmap(await answer.blob(), { premultiplyAlpha: "none", colorSpaceConversion: "none" });
            if (loaded.get(model.name) !== model) return;
            const made = gl.createTexture(), finest = gl.getExtension("EXT_texture_filter_anisotropic");
            gl.bindTexture(gl.TEXTURE_2D, made);
            gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false);
            gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, image);
            gl.generateMipmap(gl.TEXTURE_2D);
            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR);
            if (finest) gl.texParameterf(gl.TEXTURE_2D, finest.TEXTURE_MAX_ANISOTROPY_EXT, 8);
            one.texture = made;
            if (about.clear) {
                const surface = document.createElement("canvas");
                surface.width = image.width; surface.height = image.height;
                const ctx = surface.getContext("2d");
                ctx.drawImage(image, 0, 0);
                one.mask = ctx.getImageData(0, 0, image.width, image.height);
            }
            image.close();
        })().catch(() => {}).then(() => api.changed());
    }
    return one.texture ?? white;
}

// Everything a model shows now has come
async function all_there(model, state = set.state) {
    await model.ready;
    for (const node of model.nodes) picture(model, node.texture, state);
    await Promise.all([...model.pictures.values()].map(p => p.ready));
}

// Its corners at a frame, in the page's axes, three to a face; and which part each face is of
function shape(model, frame) {
    if (model.shape?.frame === frame && !model.faces_camera) return model.shape;
    const at = places(model, frame), corners = new Float32Array(model.triangles * 9), nodes = new Uint16Array(model.triangles);
    let n = 0;
    model.nodes.forEach((node, i) => {
        model.faces_camera ||= !!(node.flags & FACES_CAMERA);
        node.first_corner = n;
        for (let f = 0; f < node.faces.length; f++) {
            const c = node.faces[f] * 8, p = put(at[i], node.corners[c], node.corners[c + 1], node.corners[c + 2]);
            if (f % 3 === 0) nodes[n / 3 | 0] = i;
            corners.set([p[0], -p[1], p[2]], 3 * n++);
        }
    });
    return model.shape = { frame, at, corners, nodes };
}

// What it takes up; without what's partly clear, the lamps for one, if only the rest is asked for
function box(model, frame, only_solid) {
    const { corners, nodes } = shape(model, frame), from = [Infinity, Infinity, Infinity], to = [-Infinity, -Infinity, -Infinity];
    for (let i = 0; i < corners.length; i++) if (!only_solid || !model.textures[model.nodes[nodes[i / 9 | 0]].texture].clear) { from[i % 3] = Math.min(from[i % 3], corners[i]); to[i % 3] = Math.max(to[i % 3], corners[i]); }
    return { from, to };
}

// --- the picture -----------------------------------------------------------------------------------------------------

// What all the models together take up, at rest
function together(models) {
    const all = models.filter(m => m?.done);
    if (!all.length) return null;
    return { from: [0, 1, 2].map(i => Math.min(...all.map(m => m.box.from[i]))), to: [0, 1, 2].map(i => Math.max(...all.map(m => m.box.to[i]))) };
}

let fitted = null;
// The middle they're turned about, and how many pixels a tile has at one tile's distance for all of them to be seen
function fit(models, width, height) {
    const all = together(models);
    if (!all) return null;
    const key = models.map(m => m?.done && m.name + m.stamp).join();
    if (fitted?.key !== key) {
        const middle = [0, 1, 2].map(i => ((i === 2 ? Math.min(Math.max(all.from[i], -.3), all.to[i] - .1) : all.from[i]) + all.to[i]) / 2);
        let wide = 0, high = 0;
        for (const model of models) if (model?.done) {
            const { corners } = shape(model, model.rest);
            for (let turn = 0; turn < 360; turn += 45) {
                const { back, right, up } = eye_axes({ turn, tilt: GAME_TILT, x: 0, y: 0, z: 0 });
                for (let i = 0; i < corners.length; i += 3) {
                    const q = [corners[i] - middle[0], corners[i + 1] - middle[1], corners[i + 2] - middle[2]], away = DISTANCE - dot(q, back);
                    if (corners[i + 2] > -.3) { wide = Math.max(wide, Math.abs(dot(q, right)) / away); high = Math.max(high, Math.abs(dot(q, up)) / away); }
                }
            }
        }
        fitted = { key, middle, wide, high };
    }
    const { middle, wide, high } = fitted;
    return { middle, focus: Math.min(width / 2 / wide, height / 2 / high) * .94 };
}

let middle = [0, 0, 0], focus = 1000;                   // of what's shown

function look_with(at, width, height, c, middle, focus) {
    const { back, right, up } = eye_axes(c), eye = [0, 1, 2].map(i => middle[i] + [c.x, c.y, c.z][i] + back[i] * DISTANCE);
    gl.useProgram(at.program);
    gl.uniform3fv(at.eye, eye); gl.uniform3fv(at.right, right); gl.uniform3fv(at.up, up); gl.uniform3fv(at.back, back);
    gl.uniform2f(at.scale, 2 * focus * c.zoom / width, 2 * focus * c.zoom / height);
}

function paint(at, colour, points, kind, node = ONE) {
    gl.bindVertexArray(null);
    gl.bindBuffer(gl.ARRAY_BUFFER, dots);
    gl.bufferData(gl.ARRAY_BUFFER, points instanceof Float32Array ? points : new Float32Array(points), gl.STREAM_DRAW);
    gl.enableVertexAttribArray(0); gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 0, 0);
    gl.uniformMatrix4fv(at.node, false, node);
    gl.uniform4fv(at.colour, colour);
    gl.drawArrays(kind, 0, (points.length) / 3);
    gl.disableVertexAttribArray(0);
}

// One model on a part of the canvas (x, y from its lower left corner), in the canvas's pixels
function draw_one(model, x, y, width, height, how) {
    const { c, middle, focus, all } = how, light = how.night ? NIGHT : NOON;
    gl.viewport(x, y, width, height);
    // (points here are in the mesh's own axes, y negated)
    look_with(lines, width, height, c, middle, focus);
    gl.uniform1f(lines.nearer, 0);
    if (all && !how.hideGround) {
        const x0 = Math.floor(all.from[0] - .1) - .5, x1 = Math.ceil(all.to[0] + .1) + .5, y0 = Math.floor(-all.to[1] - .1) - .5, y1 = Math.ceil(-all.from[1] + .1) + .5, g = light.ground;
        const tile = (a, b, k, d, z = 0) => [a, b, z, k, b, z, k, d, z, a, b, z, k, d, z, a, d, z], grid = [];
        for (let i = x0; i <= x1; i++) grid.push(i, y0, 0, i, y1, 0);
        for (let i = y0; i <= y1; i++) grid.push(x0, i, 0, x1, i, 0);
        gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(1, 1);
        paint(lines, [.36 * g, .33 * g, .25 * g, 1], tile(x0, y0, x1, y1), gl.TRIANGLES);
        gl.polygonOffset(0, 0);
        if (model?.done) paint(lines, [.43 * g, .39 * g, .29 * g, 1], model.cells.flatMap(([a, b]) => tile(a - .5, b - .5, a + .5, b + .5)), gl.TRIANGLES);
        gl.disable(gl.POLYGON_OFFSET_FILL);
        paint(lines, [.26 * g, .24 * g, .18 * g, 1], grid, gl.LINES);
    }
    if (!model?.done) return;
    const frame = Math.min(how.frame ?? model.rest, 1e6), at = places(model, frame, c), plain = how.plain || how.mirror;
    look_with(solid, width, height, c, middle, focus);
    gl.uniform1f(solid.nearer, 0);
    gl.uniform3fv(solid.ambient, light.ambient); gl.uniform3fv(solid.sun, light.sun);
    gl.uniform3f(solid.sun_from, light.from[0], light.from[1], light.from[2]);
    gl.uniform1i(solid.picture, 0); gl.activeTexture(gl.TEXTURE0);
    gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(how.wires ? 1 : 0, how.wires ? 1 : 0);
    for (const clear of [false, true]) model.nodes.forEach((node, i) => {
        const about = model.textures[node.texture];
        if (about.clear !== clear || !node.faces.length) return;
        const time = clock(model, node.animation, frame);
        gl.uniformMatrix4fv(solid.node, false, at[i]);
        gl.uniform1i(solid.unlit, about.unlit && !plain); gl.uniform1i(solid.clear, clear); gl.uniform1i(solid.plain, plain);
        gl.uniform3fv(solid.colour, clear ? [.55, .7, .95] : about.players ? [.8, .72, .4] : [.72, .74, .77]);
        gl.uniform1f(solid.moved, texture_shift(about, time));
        gl.bindTexture(gl.TEXTURE_2D, plain ? white : picture(model, node.texture, how.state));
        // From behind a face isn't drawn, as in the game; without its texture it's shown, in red: there's a hole
        gl.frontFace(gl.CCW);
        if (plain && !clear) gl.disable(gl.CULL_FACE); else gl.enable(gl.CULL_FACE);
        if (clear) { gl.enable(gl.BLEND); gl.blendFuncSeparate(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA, gl.ZERO, gl.ONE); gl.depthMask(false); }
        gl.bindVertexArray(node.array);
        gl.drawElements(gl.TRIANGLES, node.faces.length, gl.UNSIGNED_SHORT, 0);
        gl.disable(gl.BLEND); gl.depthMask(true); gl.disable(gl.CULL_FACE);
    });
    gl.disable(gl.POLYGON_OFFSET_FILL);
    if (!how.wires && !how.mirror) return;
    look_with(lines, width, height, c, middle, focus);
    if (how.wires) {
        gl.uniform1f(lines.nearer, .0002);
        gl.uniform4f(lines.colour, ...(plain ? [.1, .16, .2, 1] : [.45, .95, 1, 1]));
        model.nodes.forEach((node, i) => { gl.uniformMatrix4fv(lines.node, false, at[i]); gl.bindVertexArray(node.line_array); gl.drawElements(gl.LINES, node.edges, gl.UNSIGNED_SHORT, 0); });
    }
    if (how.mirror) {
        const found = mirror(model, frame), { from, to } = model.box;
        gl.uniform1f(lines.nearer, .002);
        gl.uniform1f(lines.dot_size, Math.max(2, focus * c.zoom / DISTANCE * STEP * 1.1));
        if (found.only.length) paint(lines, [1, .16, .75, 1], found.only, gl.POINTS);
        const a = found.across, other = 1 - a, line = [[0, 0, .01], [0, 0, .01]];
        line[0][a] = line[1][a] = a ? -found.at : found.at;
        line[0][other] = (other ? -to[1] : from[0]) - .4; line[1][other] = (other ? -from[1] : to[0]) + .4;
        paint(lines, [.3, 1, .6, 1], line.flat(), gl.LINES);
    }
    gl.bindVertexArray(null);
}

// All the panes: [{model, box: the pane's element, cut: how much of its width is left out, from the left}]
function draw(panes, all_models) {
    if (!gl || failed) return;
    const ratio = devicePixelRatio, whole = canvas.getBoundingClientRect(), width = Math.round(whole.width * ratio), height = Math.round(whole.height * ratio);
    if (!width || !height) return;
    if (canvas.width !== width || canvas.height !== height) { canvas.width = width; canvas.height = height; }
    gl.disable(gl.SCISSOR_TEST);
    gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    gl.enable(gl.DEPTH_TEST); gl.depthFunc(gl.LEQUAL);
    const all = together(all_models);
    for (const { model, box, cut = 0, until = 1 } of panes) {
        const r = box.getBoundingClientRect(), x = Math.round((r.left - whole.left) * ratio), y = Math.round((whole.bottom - r.bottom) * ratio), w = Math.round(r.width * ratio), h = Math.round(r.height * ratio);
        if (!w || !h) continue;
        const best = fit(all_models, w, h);
        if (best) { middle = best.middle; focus = best.focus; }
        gl.enable(gl.SCISSOR_TEST);
        gl.scissor(x + Math.round(w * cut), y, Math.round(w * until) - Math.round(w * cut), h);
        gl.clearColor(.043, .051, .059, 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
        draw_one(model, x, y, w, h, { ...set, frame: model?.done ? frame_of(model) : 0, c: camera, middle, focus, all });
    }
    gl.disable(gl.SCISSOR_TEST);
}

// A model at the frame that's chosen: from the slider, or as it stands
const frame_of = model => set.frame === null ? model.rest : Math.min(set.frame, 1e6);

// --- places on it ---------------------------------------------------------------------------------------------------------

// Where a place is in a pane (in the page's pixels), and how far away
function project(p, width, height) {
    const { back, right, up } = eye_axes(), q = less(p, [middle[0] + camera.x + back[0] * DISTANCE, middle[1] + camera.y + back[1] * DISTANCE, middle[2] + camera.z + back[2] * DISTANCE]);
    const away = -dot(q, back), f = focus * camera.zoom / devicePixelRatio;
    return [width / 2 + f * dot(q, right) / away, height / 2 - f * dot(q, up) / away, away];
}

// A rotor spans the whole disc. A pin through clear space belongs to the surface below.
function transparent_at(model, node, corner, u, v, frame) {
    const about = model.textures[node.texture];
    if (!about.clear || set.plain || set.mirror) return false;
    const mask = model.pictures.get(node.texture + " " + image_number(about, set.state))?.mask;
    if (!mask) return false;
    const first = corner - node.first_corner;
    const value = (i, axis) => node.corners[node.faces[first + i] * 8 + axis];
    const uv = axis => (1 - u - v) * value(0, axis) + u * value(1, axis) + v * value(2, axis);
    const repeat = (x, size) => Math.floor((x - Math.floor(x)) * size);
    const x = repeat(uv(6) + texture_shift(about, clock(model, node.animation, frame)), mask.width);
    const y = repeat(uv(7), mask.height);
    return mask.data[4 * (y * mask.width + x) + 3] === 0;
}

// The first face of a model on a line, only those that look back at where it's from, as only they're drawn
function first_hit(model, from, way, frame) {
    const { corners, nodes, at } = shape(model, frame);
    let best = Infinity, face = -1;
    for (let i = 0; i < corners.length; i += 9) {
        const ax = corners[i], ay = corners[i + 1], az = corners[i + 2], e1x = corners[i + 3] - ax, e1y = corners[i + 4] - ay, e1z = corners[i + 5] - az, e2x = corners[i + 6] - ax, e2y = corners[i + 7] - ay, e2z = corners[i + 8] - az;
        const px = way[1] * e2z - way[2] * e2y, py = way[2] * e2x - way[0] * e2z, pz = way[0] * e2y - way[1] * e2x, det = e1x * px + e1y * py + e1z * pz;
        if (det < 1e-12) continue;
        const tx = from[0] - ax, ty = from[1] - ay, tz = from[2] - az, u = (tx * px + ty * py + tz * pz) / det;
        if (u < 0 || u > 1) continue;
        const qx = ty * e1z - tz * e1y, qy = tz * e1x - tx * e1z, qz = tx * e1y - ty * e1x, v = (way[0] * qx + way[1] * qy + way[2] * qz) / det;
        if (v < 0 || u + v > 1) continue;
        const t = (e2x * qx + e2y * qy + e2z * qz) / det;
        if (t > 1e-6 && t < best && !transparent_at(model, model.nodes[nodes[i / 9]], i / 3, u, v, frame)) {
            best = t; face = i / 9;
        }
    }
    return face < 0 ? null : { away: best, node: nodes[face], at: at[nodes[face]], place: [0, 1, 2].map(i => from[i] + way[i] * best) };
}

// What's under the pointer: as a pin keeps it
function hit(model, x, y, width, height) {
    if (!model?.done) return null;
    const { back, right, up } = eye_axes(), f = focus * camera.zoom / devicePixelRatio, u = (x - width / 2) / f, v = (height / 2 - y) / f;
    const eye = [0, 1, 2].map(i => middle[i] + [camera.x, camera.y, camera.z][i] + back[i] * DISTANCE), way = [0, 1, 2].map(i => u * right[i] + v * up[i] - back[i]);
    const found = first_hit(model, eye, way, frame_of(model));
    if (!found) return null;
    return { node: found.node, texture: model.nodes[found.node].texture, place: found.place, local: inside(found.at, found.place), state: set.state, frame: frame_of(model), hideGround: set.hideGround,
             camera: { turn: (camera.turn % 360 + 360) % 360, tilt: camera.tilt, zoom: camera.zoom, x: camera.x, y: camera.y, z: camera.z } };
}

// A place in the page's axes, in those of a part
function inside(m, [x, y, z]) {
    const rows = [[m[0], m[1], m[2]], [m[4], m[5], m[6]], [m[8], m[9], m[10]]], p = [x - m[12], -y - m[13], z - m[14]], det = dot(rows[0], cross(rows[1], rows[2]));
    return [dot(p, cross(rows[1], rows[2])) / det, dot(p, cross(rows[2], rows[0])) / det, dot(p, cross(rows[0], rows[1])) / det];
}

// Where a pin is now, in a pane, and whether something is before it
function pin_at(model, pin, width, height) {
    if (!model?.done || !model.nodes[pin.node]) return null;
    const { at } = shape(model, frame_of(model)), p = put(at[pin.node], ...pin.local), place = [p[0], -p[1], p[2]], [x, y, away] = project(place, width, height);
    const { back } = eye_axes(), eye = [0, 1, 2].map(i => middle[i] + [camera.x, camera.y, camera.z][i] + back[i] * DISTANCE), way = less(place, eye), found = first_hit(model, eye, way, frame_of(model));
    return { x, y, behind: !!found && found.away < 1 - .02 / away };
}

// --- is it its own mirror image --------------------------------------------------------------------------------------------

// Places all over its surface (not of what's partly clear): is there one across the middle of each? The plane is looked for
// about the middle of its box, along both axes. The numbers go round one row, so it's the same each time
function mirror(model, frame) {
    if (model.mirror && (model.mirror.frame === frame || set.playing)) return model.mirror;      // (it takes too long to do while it plays)
    const { corners, nodes } = shape(model, frame), all = [];
    let seed = 1;
    const some = () => (seed = seed * 48271 % 2147483647) / 2147483647;
    for (let i = 0; i < corners.length; i += 9) {
        if (model.textures[model.nodes[nodes[i / 9]].texture].clear) continue;
        const a = corners.subarray(i, i + 3), e = less(corners.subarray(i + 3, i + 6), a), f = less(corners.subarray(i + 6, i + 9), a), size = Math.hypot(...cross(e, f)) / 2;
        for (let n = Math.max(2, Math.ceil(size / STEP ** 2 * 1.5)); n; n--) {
            let u = some(), v = some();
            if (u + v > 1) { u = 1 - u; v = 1 - v; }
            const z = a[2] + u * e[2] + v * f[2];
            if (z > -.02) all.push(a[0] + u * e[0] + v * f[0], a[1] + u * e[1] + v * f[1], z);
        }
    }
    const grid = new Map(), cell = (x, y, z) => (Math.floor(x / FAR_OFF) + 512) * 1048576 + (Math.floor(y / FAR_OFF) + 512) * 1024 + Math.floor(z / FAR_OFF) + 512;
    for (let i = 0; i < all.length; i += 3) { const key = cell(all[i], all[i + 1], all[i + 2]); const there = grid.get(key); if (there) there.push(i); else grid.set(key, [i]); }
    const alone = (x, y, z) => {
        for (let dx = -1; dx < 2; dx++) for (let dy = -1; dy < 2; dy++) for (let dz = -1; dz < 2; dz++)
            for (const i of grid.get(cell(x + dx * FAR_OFF, y + dy * FAR_OFF, z + dz * FAR_OFF)) ?? []) if ((all[i] - x) ** 2 + (all[i + 1] - y) ** 2 + (all[i + 2] - z) ** 2 < FAR_OFF ** 2) return false;
        return true;
    };
    const count = (across, at, every, keep) => {
        let n = 0, bad = 0;
        for (let i = 0; i < all.length; i += 3 * every, n++) {
            const x = across ? all[i] : 2 * at - all[i], y = across ? 2 * at - all[i + 1] : all[i + 1];
            if (alone(x, y, all[i + 2])) { bad++; keep?.push(all[i], -all[i + 1], all[i + 2]); }
        }
        return n ? bad / n : 0;
    };
    const { from, to } = box(model, frame), every = Math.max(1, Math.floor(all.length / 3 / 4000));
    let best = { share: 2 };
    for (const across of [0, 1]) for (let n = -12; n <= 12; n++) {
        const at = (from[across] + to[across]) / 2 + n * .01, share = count(across, at, every);
        if (share < best.share - .002 || share < best.share + .002 && best.across === across && Math.abs(n) < best.off) best = { share, across, at, off: Math.abs(n) };
    }
    const only = [];
    best.share = count(best.across, best.at, 1, only);
    return model.mirror = { ...best, frame, only: new Float32Array(only) };
}

// --- pictures of it ------------------------------------------------------------------------------------------------------------

// Models beside one another on a canvas of its own, as they'd be seen by a camera: [{model, ring: a place in a part}]
function drawn(list, side, c, how) {
    const page = [canvas.width, canvas.height], out = document.createElement("canvas"), models = list.map(l => l.model), { middle, focus } = how.fit ?? fit(models, side, side), all = together(models);
    out.width = side * list.length; out.height = side;
    canvas.width = side; canvas.height = side;
    const onto = out.getContext("2d");
    list.forEach(({ model }, i) => {
        gl.disable(gl.SCISSOR_TEST); gl.enable(gl.DEPTH_TEST); gl.depthFunc(gl.LEQUAL);
        gl.clearColor(.043, .051, .059, 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
        draw_one(model, 0, 0, side, side, { state: 0, ...how, c, middle, focus, all });
        onto.drawImage(canvas, i * side, 0);
    });
    [canvas.width, canvas.height] = page;
    api.changed();
    return out;
}

const as_file = picture => new Promise(done => picture.toBlob(done, "image/jpeg", .9));

// Small, for the list at the side
async function small(name, stamp, turn) {
    const model = load(name, stamp);
    await all_there(model, 0);
    return as_file(drawn([{ model }], 160, { turn, tilt: GAME_TILT, zoom: 1.15, x: 0, y: 0, z: 0 }, {}));
}

// The place of a pin on all of them, from where it was put: the pin in the middle, with a ring round it
async function of_pin(models, pin, side = 700) {
    for (const model of models) await all_there(model, pin.state);
    const base = fit(models, side, side), c = { ...pin.camera, x: 0, y: 0, z: 0, zoom: Math.max(pin.camera.zoom, 2.5) };
    const out = drawn(models.map(model => ({ model })), side, c, { state: pin.state, frame: pin.frame, hideGround: true, fit: { middle: pin.place, focus: base.focus } }), onto = out.getContext("2d");
    onto.strokeStyle = "#ff3df2"; onto.lineWidth = 3;
    models.forEach((_, i) => { onto.beginPath(); onto.arc((i + .5) * side, side / 2, 60, 0, 7); onto.stroke(); });
    return as_file(out);
}

const api = { camera, set, load, draw, hit, pin_at, project, mirror, small, of_pin, all_there, frame_of, drawn, GAME_TILT, TICKS, start, changed: () => {},
              get canvas() { return canvas; }, get failed() { return failed; }, get focus() { return focus; }, DISTANCE, eye_axes };
return api;
})();
