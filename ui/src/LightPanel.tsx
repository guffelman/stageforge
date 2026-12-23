import ColorField from "./ColorField";
import {DAY_PARTS, fogUntil, partAt, SKIES} from "./daylight";
import Icon, {COLORS} from "./Icon";
import {stageTitle} from "./names";
import Picker from "./Picker";
import type {DayPart, Send, StageLight} from "./protocol";
import Section from "./Section";
import Slider from "./Slider";

interface Props {
  light: StageLight;
  hour: number;
  stages: string[];
  send: Send;
  onChange: (light: StageLight, live: boolean) => void;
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
const SLIDER_WIDTH = 130;
const FULL_COVER = 255;
const NEAREST_FOG = 1000;
const FARTHEST_FOG = 200000;
const UNITS_PER_METER = 100;

const toShare = (fogEnd: number) =>
  Math.log(Math.max(fogEnd, NEAREST_FOG) / NEAREST_FOG) / Math.log(FARTHEST_FOG / NEAREST_FOG);
const toFogEnd = (share: number) => NEAREST_FOG * (FARTHEST_FOG / NEAREST_FOG) ** share;

export default function LightPanel({light, hour, stages, send, onChange}: Props) {
  const index = partAt(hour);
  const part = light.parts[index];
  const change = (next: Partial<DayPart>, live: boolean) =>
    onChange({...light, parts: light.parts.map((one, at) => (at === index ? {...one, ...next} : one))}, live);
  const color = ([key, label]: [Colors, string]) => (
    <ColorField
      key={`${index} ${key}`}
      label={label}
      value={part[key]}
      onChange={(value, live) => change({[key]: value}, live)}
    />
  );

  return (
    <div className="inspector">
      <div className="subject">
        <Icon name="light" size={16} color={COLORS.light} />
        <span className="strong">Light and sky</span>
      </div>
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
        <div className="actions">
          {DAY_PARTS.map(({title, hour: shown}, at) => (
            <button
              key={title}
              className={at === index ? "action primary" : "action"}
              onClick={() => send({type: "hour", hour: shown})}
            >
              {title}
            </button>
          ))}
        </div>
        <span className="quiet">The game blends from one to the next</span>
      </Section>
      <Section title="Sky">
        {SKY.map(color)}
        <div className="value">
          <span className="label">Cloud cover</span>
          <Slider
            share={part.cloudCover / FULL_COVER}
            width={SLIDER_WIDTH}
            onChange={(share, live) => change({cloudCover: Math.round(share * FULL_COVER)}, live)}
          />
        </div>
      </Section>
      <Section title="Light">{LIGHT.map(color)}</Section>
      <Section title="Fog">
        {color(["fog", "Color"])}
        <div className="value">
          <span className="label">Hides all at</span>
          <Slider
            share={toShare(part.fogEnd)}
            width={SLIDER_WIDTH}
            onChange={(share, live) => change(fogUntil(part, toFogEnd(share)), live)}
          />
          <span>{`${Math.round(part.fogEnd / UNITS_PER_METER)} m`}</span>
        </div>
      </Section>
    </div>
  );
}
