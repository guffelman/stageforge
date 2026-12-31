import ColorField from "../controls/ColorField";
import {COLORS} from "../controls/Icon";
import Picker from "../controls/Picker";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Segments from "../controls/Segments";
import Slider from "../controls/Slider";
import Subject from "../controls/Subject";
import {DAY_PARTS, fogUntil, MUSIC_PLACES, SKIES, stageTitle} from "../courage";
import type {DayPart, Send, StageLight} from "../state/protocol";
import {useLatest} from "../state/store";
import BakeSettings from "./BakeSettings";
import ScreenSection from "./ScreenSection";
import {usePlaceWord} from "./placeWord";

interface Props {
  light: StageLight;
  dayPart: number;
  stages: string[];
  send: Send;
  onChange: (light: StageLight, preview: boolean) => void;
}

type Colors = {[Key in keyof DayPart]: DayPart[Key] extends string ? Key : never}[keyof DayPart];

const SKY: [Colors, string][] = [
  ["sky", "Sky"],
  ["horizon", "Horizon"],
  ["clouds", "Clouds"],
  ["cloudShade", "Cloud shade"],
];
const LIGHT: [Colors, string][] = [
  ["sunlight", "Sun"],
  ["moonlight", "Moon"],
  ["shade", "Shade"],
  ["actorShade", "On people"],
];
const NO_MUSIC = {key: "", title: "No music"};
const MUSIC = [NO_MUSIC, ...MUSIC_PLACES.map(({title, place}) => ({key: place, title}))];
const FULL_COVER = 255;
const NEAREST_FOG = 1000;
const FARTHEST_FOG = 200000;
const UNITS_PER_METER = 100;

const toShare = (fogEnd: number) =>
  Math.log(Math.max(fogEnd, NEAREST_FOG) / NEAREST_FOG) / Math.log(FARTHEST_FOG / NEAREST_FOG);
const toFogEnd = (share: number) => NEAREST_FOG * (FARTHEST_FOG / NEAREST_FOG) ** share;

export default function LightPanel({light, dayPart, stages, send, onChange}: Props) {
  const word = usePlaceWord();
  const {cameras} = useLatest("cameras");
  const camera = cameras.find(({name}) => name === light.camera);
  const part = light.parts[dayPart];
  const change = (next: Partial<DayPart>, preview: boolean) =>
    onChange({...light, parts: light.parts.map((one, at) => (at === dayPart ? {...one, ...next} : one))}, preview);
  const color = ([key, label]: [Colors, string]) => (
    <ColorField
      key={`${dayPart} ${key}`}
      label={label}
      value={part[key]}
      onChange={(value, preview) => change({[key]: value}, preview)}
    />
  );

  return (
    <div className="inspector">
      <Subject icon="light" color={COLORS.light} title="Light, sky and music" />
      <Section title="Start from">
        <div className="actions">
          {SKIES.map(({title, parts}) => (
            <button key={title} className="action" onClick={() => onChange({...light, sky: "", parts}, false)}>
              {title}
            </button>
          ))}
        </div>
        {stages.length > 0 && (
          <Picker
            value={light.sky === "" ? `The sky of ${word.a} in the game` : stageTitle(light.sky)}
            chosen={light.sky}
            options={stages.map((stage) => ({key: stage, title: stageTitle(stage), note: stage}))}
            onPick={(stage) => send({type: "takeSky", stage})}
          />
        )}
      </Section>
      <Section title="Music">
        <Picker
          value={(MUSIC.find(({key}) => key === light.music) ?? NO_MUSIC).title}
          chosen={light.music}
          options={MUSIC}
          onPick={(music) => onChange({...light, music}, false)}
        />
        <span className="quiet">{`Music and nature sounds of ${word.a} in the game`}</span>
      </Section>
      <Section title="Camera">
        <Picker
          value={camera?.title ?? light.camera}
          chosen={light.camera}
          options={cameras.map(({name, title, use}) => ({key: name, title, note: use}))}
          onPick={(name) => onChange({...light, camera: name}, false)}
        />
        <span className="quiet">{camera?.use}</span>
        <span className="quiet">Place a Camera Area to change it in one spot</span>
      </Section>
      <Section title="Time of day">
        <Segments
          options={DAY_PARTS.map(({title}, at) => ({key: at, title}))}
          value={dayPart}
          onPick={(at) => send({type: "hour", hour: DAY_PARTS[at].hour})}
        />
        <span className="quiet">The game blends from one to the next</span>
      </Section>
      <Section title="Sky">
        {SKY.map(color)}
        <Row label="Cloud cover">
          <Slider
            share={part.cloudCover / FULL_COVER}
            onChange={(share, preview) => change({cloudCover: Math.round(share * FULL_COVER)}, preview)}
          />
        </Row>
      </Section>
      <Section title="Light">
        {LIGHT.map(color)}
        <BakeSettings light={light} send={send} onChange={(next) => onChange(next, false)} />
      </Section>
      <Section title="Fog">
        {color(["fog", "Color"])}
        <Row label="Hides all at">
          <div className="value">
            <Slider
              share={toShare(part.fogEnd)}
              onChange={(share, preview) => change(fogUntil(part, toFogEnd(share)), preview)}
            />
            <span className="amount">{`${Math.round(part.fogEnd / UNITS_PER_METER)} m`}</span>
          </div>
        </Row>
      </Section>
      <ScreenSection screen={light.screen} onChange={(screen, preview) => onChange({...light, screen}, preview)} />
    </div>
  );
}
