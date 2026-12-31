import {COLORS} from "../controls/Icon";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Segments from "../controls/Segments";
import Slider from "../controls/Slider";
import Subject from "../controls/Subject";
import {HERO} from "../courage";
import type {LandBrush, Paint, Send} from "../state/protocol";
import {PlantSection, ShapeSection} from "./Landscape";
import {usePlaceWord} from "./placeWord";

const BRUSHES: {key: LandBrush["kind"]; title: string; meaning: string}[] = [
  {key: "raise", title: "Raise", meaning: "Hold the button down to pull the land up"},
  {key: "lower", title: "Lower", meaning: "Hold the button down to push the land down"},
  {key: "smooth", title: "Smooth", meaning: "Softens steps and spikes"},
  {key: "flatten", title: "Flatten", meaning: "Brings the land to the height where you start"},
  {key: "paint", title: "Paint", meaning: `Covers the land, and ${HERO}'s steps sound like it`},
];
const PAINTS: [Paint, string][] = [
  ["Grass", "#5d7532"],
  ["Dirt", "#836846"],
  ["Rock", "#78756e"],
  ["Sand", "#af9a6e"],
  ["Snow", "#a9b3c2"],
];
const UNITS_PER_METER = 100;

function BrushSettings({brush, send}: {brush: LandBrush; send: Send}) {
  const {kind, paint, radius, strength, smallest, largest} = brush;
  const size = Math.log(radius / smallest) / Math.log(largest / smallest);
  const resize = (share: number) => send({type: "brush", radius: smallest * (largest / smallest) ** share});
  return (
    <>
      <Section title="Brush">
        <Segments options={BRUSHES} value={kind} onPick={(next) => send({type: "brush", kind: next})} />
        <span className="quiet">{BRUSHES.find(({key}) => key === kind)?.meaning}</span>
        <Row label="Size">
          <div className="value">
            <Slider share={size} onChange={resize} />
            <span className="amount">{`${((radius * 2) / UNITS_PER_METER).toFixed(0)} m`}</span>
          </div>
        </Row>
        <Row label="Strength">
          <div className="value">
            <Slider share={strength} onChange={(share) => send({type: "brush", strength: share})} />
            <span className="amount">{`${Math.round(strength * 100)}%`}</span>
          </div>
        </Row>
        <span className="quiet">[ and ] change the size. Hold Shift to smooth</span>
      </Section>
      <Section title="Paint with">
        <Segments
          options={PAINTS.map(([key, color]) => ({
            key,
            title: key,
            mark: <div className="swatch" style={{background: color}} />,
          }))}
          value={kind === "paint" ? paint : null}
          onPick={(next) => send({type: "brush", paint: next})}
        />
      </Section>
    </>
  );
}

export default function LandPanel({brush, send}: {brush: LandBrush; send: Send}) {
  const {one} = usePlaceWord();
  return (
    <div className="inspector">
      <Subject icon="stage" color={COLORS.stage} title="Shape the land" />
      {brush.placed && <ShapeSection send={send} />}
      {brush.placed && <BrushSettings brush={brush} send={send} />}
      {brush.placed && <PlantSection send={send} />}
      <Section title="Land">
        <span className="quiet">
          {brush.placed ? "Another piece is put beside the last one" : `This ${one} has no land yet`}
        </span>
        <div className="actions">
          <button className={brush.placed ? "action" : "action primary"} onClick={() => send({type: "addLand"})}>
            Add land
          </button>
          <button className="action" onClick={() => send({type: "mode", mode: "edit"})}>
            Done shaping
          </button>
        </div>
      </Section>
    </div>
  );
}
