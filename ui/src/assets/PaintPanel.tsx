import ColorField from "../controls/ColorField";
import {COLORS} from "../controls/Icon";
import OnOff from "../controls/OnOff";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Segments from "../controls/Segments";
import Slider from "../controls/Slider";
import Subject from "../controls/Subject";
import {fileStem} from "../courage";
import type {ModelDetails, PaintBrush, PaintMaterial, PaintState, PaintView, Send} from "../state/protocol";
import {useLatest} from "../state/store";

const ACTIONS: {key: PaintBrush["action"]; title: string; meaning: string}[] = [
  {key: "paint", title: "Paint", meaning: "Hold the button down and move over the model"},
  {key: "erase", title: "Erase", meaning: "Brings back the original color"},
  {key: "fill", title: "Fill", meaning: "Click a material to paint all of it"},
  {key: "pick", title: "Pick", meaning: "Click the model to take the color it has there"},
];
const VIEWS: {key: PaintView; title: string}[] = [
  {key: "model", title: "Model"},
  {key: "colors", title: "Paint only"},
  {key: "alpha", title: "See-through only"},
];

const percent = (share: number) => `${Math.round(share * 100)}%`;

function BrushSection({paint, send}: {paint: PaintState; send: Send}) {
  const {action, color, alpha, paintsColor, paintsAlpha, radius, smallest, largest, strength, softness} = paint;
  const size = largest > 0 ? Math.log(radius / smallest) / Math.log(largest / smallest) : 0;
  const change = (brush: Partial<PaintBrush>) => send({type: "paintBrush", ...brush});
  const resize = (share: number) => change({radius: smallest * (largest / smallest) ** share});
  return (
    <Section title="Brush">
      <Segments options={ACTIONS} value={action} onPick={(next) => change({action: next})} />
      <span className="quiet">{ACTIONS.find(({key}) => key === action)?.meaning}</span>
      <Row label="Paint color">
        <OnOff on={paintsColor} onChange={(on) => change({paintsColor: on})} />
      </Row>
      {paintsColor && <ColorField label="Color" value={color} onChange={(next) => change({color: next})} />}
      <Row label="Paint see-through">
        <OnOff on={paintsAlpha} onChange={(on) => change({paintsAlpha: on})} />
      </Row>
      {paintsAlpha && (
        <Row label="See-through">
          <div className="value">
            <Slider share={1 - alpha} onChange={(share) => change({alpha: 1 - share})} />
            <span className="amount">{percent(1 - alpha)}</span>
          </div>
        </Row>
      )}
      <Row label="Size">
        <div className="value">
          <Slider share={size} onChange={resize} />
          <span className="amount">{(radius * 2).toFixed(radius < 5 ? 1 : 0)}</span>
        </div>
      </Row>
      <Row label="Strength">
        <div className="value">
          <Slider share={strength} onChange={(share) => change({strength: share})} />
          <span className="amount">{percent(strength)}</span>
        </div>
      </Row>
      <Row label="Soft edge">
        <div className="value">
          <Slider share={softness} onChange={(share) => change({softness: share})} />
          <span className="amount">{percent(softness)}</span>
        </div>
      </Row>
      <Row label="Stay on one material">
        <OnOff on={paint.staysOnMaterial} onChange={(on) => change({staysOnMaterial: on})} />
      </Row>
      <Row label="Add corners">
        <OnOff on={paint.addsCorners} onChange={(on) => change({addsCorners: on})} />
      </Row>
      <span className="quiet">
        {paint.isFull
          ? "No more corners can be added to this model"
          : "Colors sit on the corners of the model. Add corners to paint finer, except between two bones"}
      </span>
      <span className="quiet">[ and ] change the size. Hold Shift to erase, Command to pick</span>
    </Section>
  );
}

function PaintRow({material, index, isBroken, send}: {material: PaintMaterial; index: number; isBroken: boolean; send: Send}) {
  const {name, takesColor, takesAlpha, note, painted} = material;
  const isOpen = takesColor || takesAlpha;
  return (
    <div className="picture-row">
      <div className="picture-about">
        <span className="line-name">{name}</span>
        {painted && <span className="edited">Painted</span>}
        {note !== "" && <span className="quiet">{note}</span>}
        {isOpen && (
          <div className="actions">
            <button className="action small" disabled={isBroken} onClick={() => send({type: "fillPaint", material: index})}>
              Fill
            </button>
          </div>
        )}
      </div>
    </div>
  );
}

export default function PaintPanel({model, send}: {model: ModelDetails; send: Send}) {
  const paint = useLatest("paint");
  const {ready, problem, pointed, materials, view} = paint;
  const under = pointed === null ? undefined : materials[pointed];
  return (
    <div className="inspector">
      <Subject icon="actor" color={COLORS.actor} title="Paint" note={fileStem(model.file)}>
        <button className="action" onClick={() => send({type: "mode", mode: "edit"})}>Done</button>
      </Subject>
      {problem !== "" && <span className="edited">{problem}</span>}
      {!ready && problem === "" && <span className="quiet">Opening the model</span>}
      <Section title="Model">
        <span className="quiet">Every copy of this model in the game gets the paint</span>
        <Segments options={VIEWS} value={view} onPick={(next) => send({type: "paintView", view: next})} />
        <span className="quiet">
          {under === undefined ? "Point at the model to see what a material can do" : `${under.name}. ${under.note}`}
        </span>
        {(model.painted || problem !== "") && (
          <div className="actions">
            <button className="action" onClick={() => send({type: "clearPaint"})}>Take the paint off</button>
          </div>
        )}
      </Section>
      {ready && <BrushSection paint={paint} send={send} />}
      {ready && (
        <Section title="Materials" count={materials.length}>
          {materials.map((material, index) => (
            <PaintRow key={`${index} ${material.name}`} material={material} index={index} isBroken={problem !== ""} send={send} />
          ))}
        </Section>
      )}
    </div>
  );
}
