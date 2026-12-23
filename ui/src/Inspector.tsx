import Animations from "./Animations";
import Icon, {COLORS} from "./Icon";
import {KIND_NAMES, kindOf, layerOf} from "./kinds";
import {actorTitle, roomTitle, versionTitle, withCode} from "./names";
import NumberField from "./NumberField";
import type {Clips, Edit, SceneObject, Send, Triple} from "./protocol";
import Script from "./Script";
import Section from "./Section";
import TextField from "./TextField";

const AXES = ["x", "y", "z"] as const;
const UNITS_PER_DEGREE = 65536 / 360;

function withAxis(values: Triple, index: number, value: number): Triple {
  const out: Triple = [...values];
  out[index] = value;
  return out;
}

function toUnits(degrees: number): number {
  const units = Math.round(degrees * UNITS_PER_DEGREE) & 0xffff;
  return units > 0x7fff ? units - 0x10000 : units;
}

interface Props {
  stage: string;
  object: SceneObject;
  clips: Clips;
  scripts: string[];
  send: Send;
}

export default function Inspector({stage, object, clips, scripts, send}: Props) {
  const {id, tag, room, scale} = object;
  const kind = kindOf(tag);
  const isModel = kind === "model";
  const version = layerOf(tag);
  const title = actorTitle(object.name);
  const edit = (change: Edit) => send({type: "edit", id, ...change});

  return (
    <div className="inspector">
      <div className="subject">
        <div className={`dot ${kind}`} />
        <TextField
          value={object.name}
          onCommit={(name) => {
            if (name.length > 0 && (isModel || name.length < 8)) edit({name});
          }}
        />
        <button className="tool-button" onClick={() => send({type: "duplicate"})}>
          <Icon name="copy" />
        </button>
        <button className="tool-button" onClick={() => send({type: "remove"})}>
          <Icon name="remove" color={COLORS.remove} />
        </button>
      </div>
      {title !== object.name && <span className="known">{withCode(title, object.name)}</span>}
      <Section title="Transform">
        <span className="label">Position</span>
        <div className="triple">
          {AXES.map((axis, index) => (
            <NumberField
              key={axis}
              axis={axis}
              value={object.position[index] ?? 0}
              step={2}
              onChange={(value, live) => edit({position: withAxis(object.position, index, value), live})}
            />
          ))}
        </div>
        <span className="label">Facing</span>
        <div className="triple">
          {AXES.map((axis, index) =>
            isModel || axis === "y" ? (
              <NumberField
                key={axis}
                axis={axis}
                value={(object.angle[index] ?? 0) / UNITS_PER_DEGREE}
                step={1}
                onChange={(value, live) => edit({angle: withAxis(object.angle, index, toUnits(value)), live})}
              />
            ) : null,
          )}
        </div>
        {scale !== null && (
          <>
            <span className="label">Scale</span>
            <div className="triple">
              {AXES.map((axis, index) => (
                <NumberField
                  key={axis}
                  axis={axis}
                  value={scale[index] ?? 1}
                  step={0.02}
                  onChange={(value, live) => edit({scale: withAxis(scale, index, value), live})}
                />
              ))}
            </div>
          </>
        )}
      </Section>
      {clips.clips.length > 0 && <Animations clips={clips} send={send} />}
      {!isModel && <Script object={object} scripts={scripts} send={send} />}
      {!isModel && (
        <Section title="Settings">
          <div className="pair">
            <span className="label">Params</span>
            <TextField
              value={object.params}
              onCommit={(params) => {
                if (/^[0-9a-fA-F]{1,8}$/.test(params)) edit({params});
              }}
            />
          </div>
        </Section>
      )}
      <Section title="Details">
        <div className="pair">
          <span className="label">Kind</span>
          <span>{KIND_NAMES[kind]}</span>
        </div>
        <div className="pair">
          <span className="label">{isModel ? "File" : "Room"}</span>
          <span className="line-name">{isModel ? object.model.split("/").pop() : roomTitle(stage, room)}</span>
        </div>
        {!isModel && (
          <div className="pair">
            <span className="label">Shown in</span>
            <span>{version === null ? "Every version" : `Version ${version}  ${versionTitle(stage, room, version)}`}</span>
          </div>
        )}
      </Section>
    </div>
  );
}
