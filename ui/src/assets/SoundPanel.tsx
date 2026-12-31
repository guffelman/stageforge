import {useEffect, useState} from "react";

import Empty from "../controls/Empty";
import Icon, {COLORS} from "../controls/Icon";
import OnOff from "../controls/OnOff";
import type {PanelProps} from "../controls/panel";
import Slider from "../controls/Slider";
import Waveform, {type Marker} from "../controls/Waveform";
import {gameSoundOf, isMusic, isOwnSound, soundKey, soundTitle} from "../courage";
import type {OpenSound, Send, SoundEdit} from "../state/protocol";
import {useGoTo, useLatest} from "../state/store";

const HEAD = 36;
const CONTROLS = 36;
const PADDING = 10;
const LONGEST_FADE = 10;
const SHORTEST = 0.05;

function clock(seconds: number) {
  const minutes = Math.floor(seconds / 60);
  return `${minutes}:${(seconds - minutes * 60).toFixed(1).padStart(4, "0")}`;
}

interface AmountProps {
  title: string;
  value: number;
  most: number;
  shown: string;
  onChange: (value: number, preview: boolean) => void;
}

function Amount({title, value, most, shown, onChange}: AmountProps) {
  return (
    <div className="value">
      <span className="quiet">{title}</span>
      <Slider share={Math.min(1, value / most)} onChange={(share, preview) => onChange(share * most, preview)} />
      <span className="amount">{shown}</span>
    </div>
  );
}

function Editor({sound, width, height, send}: PanelProps & {sound: OpenSound}) {
  const {seconds, peaks, loudest, evenVolume} = sound;
  const {at: heard} = useLatest("heard");
  const [draft, setDraft] = useState<Partial<SoundEdit>>({});
  useEffect(() => setDraft({}), [sound]);
  const {from, to, volume, fadeIn, fadeOut, loops, loopFrom} = {...sound, ...draft};
  const change = (edit: Partial<SoundEdit>, preview: boolean) => {
    setDraft(edit);
    if (!preview) send({type: "editSound", ...edit});
  };
  const beforeEnd = (at: number) => Math.min(at, to - SHORTEST);
  const markers: Marker[] = [
    {
      key: "from",
      title: "Start",
      at: from,
      color: COLORS.arrival,
      onMove: (at, preview) => change({from: beforeEnd(at)}, preview),
    },
    {
      key: "to",
      title: "End",
      at: to,
      color: COLORS.remove,
      onMove: (at, preview) => change({to: Math.max(at, from + SHORTEST)}, preview),
    },
  ];
  if (loops) {
    markers.push({
      key: "loop",
      title: "Repeats from",
      at: Math.max(loopFrom, from),
      color: COLORS.path,
      onMove: (at, preview) => change({loopFrom: Math.max(from, beforeEnd(at))}, preview),
    });
  }
  return (
    <div className="column">
      <div className="sound-body">
        <Waveform
          peaks={peaks}
          seconds={seconds}
          from={from}
          to={to}
          markers={markers}
          heard={heard}
          width={width - 2 * PADDING}
          height={Math.max(40, height - CONTROLS - 2 * PADDING)}
          onPick={(at) => send({type: "playSound", at: Math.max(from, Math.min(at, to))})}
        />
      </div>
      <div className="sound-controls" style={{height: CONTROLS}}>
        <Amount
          title="Volume"
          value={volume}
          most={loudest}
          shown={`${Math.round(volume * 100)}%`}
          onChange={(value, preview) => change({volume: value}, preview)}
        />
        <button className="action" onClick={() => change({volume: evenVolume}, false)}>Even loudness</button>
        <Amount
          title="Fade in"
          value={fadeIn}
          most={LONGEST_FADE}
          shown={`${fadeIn.toFixed(1)} s`}
          onChange={(value, preview) => change({fadeIn: value}, preview)}
        />
        {!loops && (
          <Amount
            title="Fade out"
            value={fadeOut}
            most={LONGEST_FADE}
            shown={`${fadeOut.toFixed(1)} s`}
            onChange={(value, preview) => change({fadeOut: value}, preview)}
          />
        )}
        {isMusic(sound.name) && (
          <div className="value">
            <span className="quiet">Repeats</span>
            <OnOff on={loops} onChange={(on) => change({loops: on}, false)} />
          </div>
        )}
      </div>
    </div>
  );
}

function Listen({sound: {from, to}, send}: {sound: OpenSound; send: Send}) {
  const {at} = useLatest("heard");
  const playing = at !== null;
  return (
    <div className="value">
      <span className="quiet">{`${clock((at ?? from) - from)} / ${clock(to - from)}`}</span>
      <button className="action primary" onClick={() => send(playing ? {type: "stopSound"} : {type: "playSound", at: from})}>
        <Icon name={playing ? "stop" : "play"} size={12} color={COLORS.white} />
        <span>{playing ? "Stop" : "Listen"}</span>
      </button>
    </div>
  );
}

function InGame({number, send}: {number: number; send: Send}) {
  const {connected} = useLatest("live");
  if (!connected) return null;
  return (
    <button className="action" onClick={() => send({type: "playInGame", number})}>
      <Icon name="play" size={12} />
      <span>Listen in the game</span>
    </button>
  );
}

function noteOf({name, source}: OpenSound) {
  if (isOwnSound(name)) return `self:playSound("${soundKey(name)}") in a script`;
  return source === "" ? (gameSoundOf(name)?.code ?? name) : source;
}

export default function SoundPanel({width, height, send}: PanelProps) {
  const {sound} = useLatest("sound");
  const goTo = useGoTo();
  if (sound === null) {
    return (
      <Empty icon="sound" text="Open music or a sound effect of the game, or add a sound of your own" height={height}>
        <button className="action" onClick={() => goTo("game/music")}>Show music</button>
        <button className="action" onClick={() => goTo("game/sounds")}>Show sound effects</button>
        <button className="action" onClick={() => send({type: "addSound"})}>Add a sound</button>
      </Empty>
    );
  }
  const {name, source, changed, problem} = sound;
  const effect = gameSoundOf(name);
  const isSilent = source === "" && !isMusic(name);
  const missing = problem === "" && isSilent ? "Only the game can play this sound. Replace it with a file of your own" : problem;
  const room = height - HEAD;
  return (
    <div className="column">
      <div className="script-head" style={{height: HEAD}}>
        <Icon name="sound" color={COLORS.area} />
        <span className="strong">{effect?.title ?? soundTitle(isMusic(name) ? name : soundKey(name))}</span>
        <span className="quiet">{noteOf(sound)}</span>
        <div className="grow" />
        {effect !== undefined && <InGame number={effect.number} send={send} />}
        {missing === "" && <Listen sound={sound} send={send} />}
        <button className="action" onClick={() => send({type: "loadSound"})}>Replace</button>
        {!isSilent && <button className="action" onClick={() => send({type: "exportSound"})}>Edit as .wav</button>}
        {changed && <button className="action" onClick={() => send({type: "restoreSound"})}>{isOwnSound(name) ? "Remove" : "Use original"}</button>}
      </div>
      {missing === "" ? (
        <Editor sound={sound} width={width} height={room} send={send} />
      ) : (
        <Empty icon={problem === "" ? "sound" : "warning"} text={missing} height={room} />
      )}
    </div>
  );
}
