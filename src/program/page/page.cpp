#include "program/page/page.h"
#include "stock/strings/writer/writer.h"

stock::text program::page_write ( const stock::text& title ) {

	stock::writer out;

	out.add ( "<!doctype html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n<meta name=\"viewport\" content=\"width=device-width\">\n<title>" );

	for ( int32_t i = 0; i < title.size ( ); i++ ) {

		char letter = title [ i ];

		if ( letter == '<' )
			out.add ( "&lt;" );
		else if ( letter == '&' )
			out.add ( "&amp;" );
		else
			out.letter ( letter );

	}

	out.add ( R"page(</title>
<style>
	html, body { margin: 0; height: 100%; background: #16171a; color: #d6d8dc; font: 14px system-ui, sans-serif; overflow: hidden; }
	canvas { display: block; width: 100vw; height: 100vh; object-fit: contain; outline: none; touch-action: none; }
	#note { position: fixed; left: 50%; top: 50%; transform: translate(-50%, -50%); padding: 6px 12px; border-radius: 4px; background: #16171a; }
	#lock { position: fixed; right: 12px; bottom: 12px; padding: 6px 12px; border: 0; border-radius: 4px; background: #33363c; color: inherit; font: inherit; }
	[hidden] { display: none !important; }
</style>
</head>
<body>
<canvas id="game" tabindex="0"></canvas>
<div id="note">Connecting</div>
<button id="lock" hidden>Lock the mouse</button>
<script>
"use strict";
const game = document.getElementById("game");
const note = document.getElementById("note");
const lock = document.getElementById("lock");
const paint = game.getContext("2d");
const line = new WebSocket((location.protocol === "https:" ? "wss://" : "ws://") + location.host + "/play");
let playing = false;
let shown = 0;
let film = null;
let whole = false;
let last = 0;
let speaker = null;
let next = 0;

line.binaryType = "arraybuffer";

function say(words) {
	if (line.readyState === WebSocket.OPEN)
		line.send(words);
}

function act(words) {
	if (playing)
		say(words);
}

line.onopen = async () => {
	say("open " + location.hash.slice(1));
	if (await films())
		say("film");
};

line.onclose = () => {
	playing = false;
	lock.hidden = true;
	note.hidden = false;
	note.textContent = shown > 0 ? "The connection has ended" : "The game did not let this page in";
};

line.onmessage = (got) => {
	if (typeof got.data === "string") {
		playing = got.data === "playing";
		lock.hidden = !playing;
		return;
	}
	const bytes = new DataView(got.data);
	if (bytes.getUint8(0) === 1)
		see(bytes.getUint32(1), new Uint8Array(got.data, 5));
	else if (bytes.getUint8(0) === 3)
		follow(bytes.getUint32(1), bytes.getUint8(5) === 1, new Uint8Array(got.data, 6));
	else
		hear(bytes.getUint8(1), bytes.getUint32(2), new Int16Array(got.data, 6));
};

const kind = { codec: "vp8", optimizeForLatency: true, colorSpace: { primaries: "bt709", transfer: "iec61966-2-1", matrix: "smpte170m", fullRange: false } };

async function films() {
	try {
		return "VideoDecoder" in window && (await VideoDecoder.isConfigSupported(kind)).supported;
	} catch {
		return false;
	}
}

function follow(number, first, bytes) {
	last = number;
	if (first && !whole) {
		film = new VideoDecoder({
			output: (picture) => put(picture.timestamp / 1000, picture, picture.displayWidth, picture.displayHeight),
			error: () => {
				whole = false;
				say("again");
				say("seen " + last);
			}
		});
		film.configure(kind);
		whole = true;
	}
	if (whole)
		film.decode(new EncodedVideoChunk({ type: first ? "key" : "delta", timestamp: number * 1000, data: bytes }));
	else
		say("seen " + number);
}

async function see(number, bytes) {
	const picture = await createImageBitmap(new Blob([bytes], { type: "image/jpeg" }));
	put(number, picture, picture.width, picture.height);
}

function put(number, picture, width, height) {
	if (number > shown) {
		shown = number;
		note.hidden = true;
		if (game.width !== width || game.height !== height) {
			game.width = width;
			game.height = height;
		}
		paint.drawImage(picture, 0, 0);
	}
	picture.close();
	say("seen " + number);
}

function hear(channels, rate, samples) {
	if (!speaker || speaker.state !== "running")
		return;
	const count = samples.length / channels;
	const piece = speaker.createBuffer(channels, count, rate);
	for (let c = 0; c < channels; c++) {
		const side = piece.getChannelData(c);
		for (let i = 0; i < count; i++)
			side[i] = samples[i * channels + c] / 32768;
	}
	if (next < speaker.currentTime || next > speaker.currentTime + 0.3)
		next = speaker.currentTime + 0.05;
	const source = speaker.createBufferSource();
	source.buffer = piece;
	source.connect(speaker.destination);
	source.start(next);
	next += count / rate;
}

function spot(from) {
	const box = game.getBoundingClientRect();
	const scale = Math.min(box.width / game.width, box.height / game.height);
	const x = (from.clientX - box.left - (box.width - game.width * scale) / 2) / scale;
	const y = (from.clientY - box.top - (box.height - game.height * scale) / 2) / scale;
	return { x, y, unit: 1 / scale };
}

function place(from) {
	const at = spot(from);
	act("at " + Math.round(at.x) + " " + Math.round(at.y));
}

function touch(how, from) {
	const at = spot(from);
	const tool = from.pointerType === "touch" ? 0 : from.buttons & 32 ? 2 : 1;
	if (how === "touch")
		act("unit " + at.unit.toFixed(4));
	act([how, from.pointerId & 0xffff, tool, from.buttons & 33 ? 1 : 0, from.buttons & 2 ? 1 : 0, at.x.toFixed(2), at.y.toFixed(2), from.pressure.toFixed(3), from.tiltX, from.tiltY, from.twist].join(" "));
}

addEventListener("keydown", (key) => {
	if (!playing || ["F5", "F11", "F12"].includes(key.code))
		return;
	key.preventDefault();
	if (!key.repeat)
		act("down " + key.code);
	if ([...key.key].length === 1 && !key.ctrlKey && !key.metaKey)
		act("text " + key.key);
});

addEventListener("keyup", (key) => act("up " + key.code));
addEventListener("blur", () => act("away"));
game.addEventListener("contextmenu", (menu) => menu.preventDefault());

game.addEventListener("pointermove", (move) => {
	if (move.pointerType !== "mouse") {
		touch("slide", move);
		return;
	}
	if (document.pointerLockElement !== game)
		place(move);
	if (move.movementX || move.movementY)
		act("turn " + move.movementX + " " + move.movementY);
});

addEventListener("pointerdown", () => {
	speaker = speaker || new AudioContext();
	speaker.resume();
}, true);

game.addEventListener("pointerdown", (down) => {
	if (down.pointerType === "mouse")
		return;
	down.preventDefault();
	game.focus();
	touch("touch", down);
});

for (const [name, how] of [["pointerup", "lift"], ["pointercancel", "drop"]])
	game.addEventListener(name, (end) => {
		if (end.pointerType !== "mouse")
			touch(how, end);
	});

game.addEventListener("mousedown", (press) => {
	press.preventDefault();
	game.focus();
	if (document.pointerLockElement !== game)
		place(press);
	act("press " + press.button);
});

addEventListener("mouseup", (press) => act("release " + press.button));

game.addEventListener("wheel", (turn) => {
	turn.preventDefault();
	act("wheel " + -Math.sign(turn.deltaY));
}, { passive: false });

lock.onclick = () => {
	lock.blur();
	game.requestPointerLock();
};

document.addEventListener("pointerlockchange", () => lock.hidden = !playing || document.pointerLockElement === game);
</script>
</body>
</html>
)page" );

	return out.take ( );

}