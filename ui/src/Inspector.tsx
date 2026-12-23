import Animations from "./Animations";
import ExitSection from "./ExitSection";
import Icon, {COLORS} from "./Icon";
import KindDot from "./KindDot";
import {isExitRow, KIND_NAMES} from "./kinds";
import {objectTitle, roomTitle, versionTitle, withCode} from "./names";
import type {Clips, Edit, ListedObject, Places, SceneObject, Send} from "./protocol";
import Script from "./Script";
import Section from "./Section";
import SettingsSection from "./SettingsSection";
import TextField from "./TextField";
import Transform from "./Transform";
import UseSection from "./UseSection";

interface Props {
  stage: string;
  object: SceneObject;
  objects: ListedObject[];
  places: Places;
  clips: Clips;
  scripts: string[];
  send: Send;
}

function Subject({object, edit, send}: {object: SceneObject; edit: (change: Edit) => void; send: Send}) {
  if (isExitRow(object)) {
    return (
      <div className="subject">
        <KindDot kind={object.kind} />
        <span className="strong">{objectTitle(object)}</span>
      </div>
    );
  }
  const title = objectTitle(object);
  return (
    <>
      <div className="subject">
        <KindDot kind={object.kind} />
        <TextField
          value={object.name}
          onCommit={(name) => edit({name})}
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

export default function Inspector({stage, object, objects, places, clips, scripts, send}: Props) {
  const {id, tag, room, exit, layer: version} = object;
  const isModel = tag === "MODL";
  const isRow = isExitRow(object);
  const isActor = !isModel && !isRow;
  const edit = (change: Edit) => send({type: "edit", id, ...change});

  return (
    <div className="inspector">
      <Subject object={object} edit={edit} send={send} />
      {isRow && <span className="known">{object.placed ? FLOOR_MEANING : NUMBER_MEANING}</span>}
      {!isRow && <Transform object={object} isModel={isModel} edit={edit} />}
      {isModel && <UseSection use={object.use} onChange={(use) => edit({use})} />}
      {exit !== null && <ExitSection exit={exit} places={places} send={send} onChange={(next) => edit({exit: next})} />}
      {clips.clips.length > 0 && <Animations clips={clips} send={send} />}
      {isActor && <Script object={object} scripts={scripts} send={send} />}
      {isActor && <SettingsSection object={object} objects={objects} edit={edit} send={send} />}
      <Section title="Details">
        <div className="pair">
          <span className="label">Kind</span>
          <span>{KIND_NAMES[object.kind].one}</span>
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
