import type {LandBrush, Paint, Send} from "./protocol";
import Section from "./Section";
import Slider from "./Slider";

const BRUSHES: {kind: LandBrush["kind"]; title: string; meaning: string}[] = [
  {kind: "raise", title: "Raise", meaning: "Hold the button down to pull the land up"},
  {kind: "lower", title: "Lower", meaning: "Hold the button down to push the land down"},
  {kind: "smooth", title: "Smooth", meaning: "Softens steps and spikes"},
  {kind: "flatten", title: "Flatten", meaning: "Brings the land to the height where you start"},
  {kind: "paint", title: "Paint", meaning: "Covers the land, and Link's steps sound like it"},
];
const PAINTS: [Paint, string][] = [
  ["Grass", "#5d7532"],
  ["Dirt", "#836846"],
  ["Rock", "#78756e"],
  ["Sand", "#cdb787"],
  ["Snow", "#e2e8f2"],
];
const SMALLEST = 200;
const LARGEST = 4000;
const SLIDER_WIDTH = 150;
const UNITS_PER_METER = 100;

const toShare = (radius: number) => Math.log(radius / SMALLEST) / Math.log(LARGEST / SMALLEST);
const toRadius = (share: number) => SMALLEST * (LARGEST / SMALLEST) ** share;

function BrushSettings({brush, send}: {brush: LandBrush; send: Send}) {
  const {kind, paint, radius, strength} = brush;
  return (
    <>
      <Section title="Brush">
        <div className="actions">
          {BRUSHES.map((one) => (
            <button
              key={one.kind}
              className={one.kind === kind ? "action primary" : "action"}
              onClick={() => send({type: "brush", kind: one.kind})}
            >
              {one.title}
            </button>
          ))}
        </div>
        <span className="quiet">{BRUSHES.find((one) => one.kind === kind)?.meaning}</span>
        <div className="value">
          <span className="label">Size</span>
          <Slider share={toShare(radius)} width={SLIDER_WIDTH} onChange={(share) => send({type: "brush", radius: toRadius(share)})} />
          <span>{`${((radius * 2) / UNITS_PER_METER).toFixed(0)} m`}</span>
        </div>
        <div className="value">
          <span className="label">Strength</span>
          <Slider share={strength} width={SLIDER_WIDTH} onChange={(share) => send({type: "brush", strength: share})} />
          <span>{`${Math.round(strength * 100)}%`}</span>
        </div>
        <span className="quiet">[ and ] change the size. Hold Shift to smooth</span>
      </Section>
      <Section title="Paint with">
        <div className="actions">
          {PAINTS.map(([name, color]) => (
            <button
              key={name}
              className={kind === "paint" && name === paint ? "action primary" : "action"}
              onClick={() => send({type: "brush", paint: name})}
            >
              <div className="swatch" style={{background: color}} />
              <span>{name}</span>
            </button>
          ))}
        </div>
      </Section>
    </>
  );
}

export default function LandPanel({brush, send}: {brush: LandBrush; send: Send}) {
  return (
    <div className="inspector">
      {brush.placed && <BrushSettings brush={brush} send={send} />}
      <Section title="Land">
        <span className="quiet">
          {brush.placed ? "Another piece is put beside the last one" : "This stage has no land yet"}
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
