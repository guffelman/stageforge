import {useState} from "react";

import Icon, {COLORS} from "../../controls/Icon";
import {fileTitle} from "../names";
import type {PanelProps} from "../../controls/panel";
import Picker from "../../controls/Picker";
import type {Send, SoundMoment} from "../../state/protocol";
import {isGameSound, OWN_SOUND, SOUND_EFFECTS, useSoundOptions} from "../soundEffects";
import {useLatest} from "../../state/store";

const USUAL_MOMENTS = ["notice", "swing", "slam", "step", "planted", "hurt", "stagger", "die"];
const VOICE = "voice/";
const SOUND = "sound/";

const keyOf = ({name, isVoice}: SoundMoment) => `${isVoice ? VOICE : SOUND}${name}`;
const without = (sounds: string[], at: number) => sounds.filter((_, index) => index !== at);

function PlayedSound({sound, onRemove, send}: {sound: string; onRemove: () => void; send: Send}) {
  const {changed} = useLatest("sound");
  const {connected} = useLatest("live");
  const isGame = isGameSound(sound);
  const own = `${OWN_SOUND}${sound}`;
  const isGone = !isGame && !changed.includes(own);
  const title = isGame ? SOUND_EFFECTS.find(({number}) => number === Number(sound))?.title : fileTitle(sound);
  const canHear = isGame ? connected : !isGone;
  const hear = () => send(isGame ? {type: "playInGame", number: Number(sound)} : {type: "hearSound", name: own});
  return (
    <div className="chip played-sound">
      {canHear && <div onClick={hear}><Icon name="play" size={10} color={COLORS.arrival} /></div>}
      {isGone && <Icon name="warning" size={11} color={COLORS.remove} />}
      <span onClick={() => !isGone && !isGame && send({type: "openSound", name: own})}>{title}</span>
      <div onClick={onRemove}><Icon name="close" size={9} color={COLORS.quiet} /></div>
    </div>
  );
}

function Moment({moment, send}: {moment: SoundMoment; send: Send}) {
  const options = useSoundOptions();
  const {name, isVoice, sounds} = moment;
  const set = (next: string[]) => send({type: "setMomentSounds", name, isVoice, sounds: next});
  return (
    <div className="moment">
      <Icon name={isVoice ? "talk" : "sound"} size={13} color={isVoice ? COLORS.actor : COLORS.area} />
      <span className="strong moment-name">{fileTitle(name)}</span>
      <div className="moment-sounds">
        {sounds.map((sound, at) => (
          <PlayedSound key={`${sound} ${at}`} sound={sound} onRemove={() => set(without(sounds, at))} send={send} />
        ))}
      </div>
      <Picker value="Add a sound" options={options} onPick={(key) => set([...sounds, key])} />
    </div>
  );
}

export default function CreatureSounds({width, height, send}: PanelProps) {
  const {sounds, clips} = useLatest("moves");
  const [added, setAdded] = useState<SoundMoment[]>([]);
  const known = new Set(sounds.map(keyOf));
  const moments = [...added.filter((moment) => !known.has(keyOf(moment))), ...sounds];
  const shown = new Set(moments.map(keyOf));
  const choices = [...new Set([...USUAL_MOMENTS, ...clips])]
    .flatMap((name) => [
      {key: `${SOUND}${name}`, title: fileTitle(name), note: "sound"},
      {key: `${VOICE}${name}`, title: fileTitle(name), note: "voice"},
    ])
    .filter(({key}) => !shown.has(key));
  const add = (key: string) => setAdded([{name: key.slice(key.indexOf("/") + 1), isVoice: key.startsWith(VOICE), sounds: []}, ...added]);
  return (
    <div className="moments" style={{width, height}}>
      <div className="moment">
        <span className="quiet grow">One of a moment's sounds plays each time. A voice waits until the last line is over.</span>
        <Picker value="Add a moment" options={choices} onPick={add} />
      </div>
      {moments.map((moment) => (
        <Moment key={keyOf(moment)} moment={moment} send={send} />
      ))}
    </div>
  );
}
