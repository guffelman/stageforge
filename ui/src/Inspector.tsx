import Animations from "./Animations";
import ExitSection, {type Places} from "./ExitSection";
import Icon, {COLORS} from "./Icon";
import {isExitRow, KIND_NAMES, kindOf, layerOf} from "./kinds";
import {objectTitle, roomTitle, versionTitle, withCode} from "./names";
import type {Clips, Edit, SceneObject, Send} from "./protocol";
import Script from "./Script";
import Section from "./Section";
import TextField from "./TextField";
import Transform from "./Transform";

interface Props {
  stage: string;
  object: SceneObject;
  places: Places;
  clips: Clips;
  scripts: string[];
  send: Send;
}

function Subject({object, isModel, edit, send}: {object: SceneObject; isModel: boolean; edit: (change: Edit) => void; send: Send}) {
  if (isExitRow(object)) {
    return (
      <div className="subject">
        <div className={`dot ${kindOf(object)}`} />
        <span className="strong">{objectTitle(object)}</span>
      </div>
    );
  }
  const title = objectTitle(object);
  return (
    <>
      <div className="subject">
        <div className={`dot ${kindOf(object)}`} />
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
    </>
  );
}

const FLOOR_MEANING = "The ground itself leads here. Changing it moves every piece of ground that uses this exit";
const NUMBER_MEANING = "People, events and the story use this exit by its number. Boxes and doors keep their own";

export default function Inspector({stage, object, places, clips, scripts, send}: Props) {
  const {id, tag, room, exit} = object;
  const isModel = tag === "MODL";
  const isRow = isExitRow(object);
  const isActor = !isModel && !isRow;
  const version = layerOf(tag);
  const edit = (change: Edit) => send({type: "edit", id, ...change});

  return (
    <div className="inspector">
      <Subject object={object} isModel={isModel} edit={edit} send={send} />
      {isRow && <span className="known">{object.placed ? FLOOR_MEANING : NUMBER_MEANING}</span>}
      {!isRow && <Transform object={object} isModel={isModel} edit={edit} />}
      {exit !== null && <ExitSection exit={exit} places={places} send={send} onChange={(next) => edit({exit: next})} />}
      {clips.clips.length > 0 && <Animations clips={clips} send={send} />}
      {isActor && <Script object={object} scripts={scripts} send={send} />}
      {isActor && (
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
          <span>{KIND_NAMES[kindOf(object)]}</span>
        </div>
        <div className="pair">
          <span className="label">{isModel ? "File" : "Room"}</span>
          <span className="line-name">{isModel ? object.model.split("/").pop() : roomTitle(stage, room)}</span>
        </div>
        {isActor && (
          <div className="pair">
            <span className="label">Shown in</span>
            <span>{version === null ? "Every version" : `Version ${version}  ${versionTitle(stage, room, version)}`}</span>
          </div>
        )}
      </Section>
    </div>
  );
}
