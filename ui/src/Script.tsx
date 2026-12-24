import {PLAYER} from "./groups";
import Icon, {COLORS} from "./Icon";
import {actorTitle} from "./names";
import type {SceneObject, Send} from "./protocol";
import Section from "./Section";
import {useLatest} from "./store";

const STAGE = "stage";

export default function Script({object, send}: {object: SceneObject; send: Send}) {
  const {stage} = useLatest("scene");
  const {scripts} = useLatest("files");
  const {script, name: actor} = object;
  const others = scripts.filter((other) => other.stage === stage && other.name !== STAGE && other.name !== script);
  const everyOne = scripts.some((other) => other.stage === "" && other.name === actor);
  return (
    <Section title="Script">
      {script !== "" && (
        <div className="value">
          <span className="line-name">{`${script}.luau`}</span>
          <div className="grow" />
          <button className="action" onClick={() => send({type: "openScript", stage, name: script})}>
            <Icon name="edit" />
            <span>Edit</span>
          </button>
          <button className="tool-button" onClick={() => send({type: "setScript", name: ""})}>
            <Icon name="remove" color={COLORS.remove} />
          </button>
        </div>
      )}
      <div className="actions">
        {script === "" && (
          <button className="action primary" onClick={() => send({type: "newScript"})}>
            <Icon name="script" color={COLORS.white} />
            <span>New script</span>
          </button>
        )}
        {actor !== PLAYER && (
          <button className="action" onClick={() => send({type: "actorScript", name: actor})}>
            <Icon name="script" />
            <span>{everyOne ? `Edit script of every ${actorTitle(actor)}` : `Script every ${actorTitle(actor)}`}</span>
          </button>
        )}
        {others.map(({name}) => (
          <button key={name} className="action" onClick={() => send({type: "setScript", name})}>
            {`Use ${name}`}
          </button>
        ))}
      </div>
    </Section>
  );
}
