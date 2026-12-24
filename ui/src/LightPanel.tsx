import ColorField from "./ColorField";
import {DAY_PARTS, fogUntil, SKIES} from "./daylight";
import {COLORS} from "./Icon";
import {stageTitle} from "./names";
import Picker from "./Picker";
import type {DayPart, Send, StageLight} from "./protocol";
import Row from "./Row";
import Section from "./Section";
import Segments from "./Segments";
import Slider from "./Slider";
import Subject from "./Subject";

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
const FULL_COVER = 255;
const NEAREST_FOG = 1000;
const FARTHEST_FOG = 200000;
const UNITS_PER_METER = 100;

const toShare = (fogEnd: number) =>
  Math.log(Math.max(fogEnd, NEAREST_FOG) / NEAREST_FOG) / Math.log(FARTHEST_FOG / NEAREST_FOG);
const toFogEnd = (share: number) => NEAREST_FOG * (FARTHEST_FOG / NEAREST_FOG) ** share;

export default function LightPanel({light, dayPart, stages, send, onChange}: Props) {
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
      <Subject icon="light" color={COLORS.light} title="Light and sky" />
      <Section title="Start from">
        <div className="actions">
          {SKIES.map(({title, parts}) => (
            <button key={title} className="action" onClick={() => onChange({sky: "", parts}, false)}>
              {title}
            </button>
          ))}
        </div>
        {stages.length > 0 && (
          <Picker
            value={light.sky === "" ? "The sky of a stage in the game" : stageTitle(light.sky)}
            chosen={light.sky}
            options={stages.map((stage) => ({key: stage, title: stageTitle(stage), note: stage}))}
            onPick={(stage) => send({type: "takeSky", stage})}
          />
        )}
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
      <Section title="Light">{LIGHT.map(color)}</Section>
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
    </div>
  );
}
