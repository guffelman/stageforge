import Icon, {COLORS} from "../controls/Icon";
import Picker from "../controls/Picker";
import Section from "../controls/Section";
import {actorTitle, fileTitle, PLAYER} from "../courage";
import {allBehaviors, behaviorKey, isBuiltIn, placeOfScript} from "../project/plugins";
import PropertyRows from "../project/PropertyRows";
import type {SceneObject, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import ScriptLinks from "./ScriptLinks";

const STAGE = "stage";

export default function Script({object, send}: {object: SceneObject; send: Send}) {
  const {stage} = useLatest("scene");
  const {scripts} = useLatest("files");
  const {script, scriptValues, name: actor} = object;
  const {plugins, about} = useLatest("plugins");
  const place = placeOfScript(script, stage);
  const own = scripts.find((other) => other.stage === place.stage && other.name === place.name);
  const behaviors = allBehaviors(scripts, plugins).map(({plugin, script: {name}}) => ({
    key: behaviorKey(plugin, name),
    title: fileTitle(name),
  }));
  const others = scripts.filter((other) => other.stage === stage && other.name !== STAGE && other.name !== script);
  const everyOne = scripts.some((other) => other.stage === "" && other.name === actor);
  return (
    <Section title="Script">
      {script !== "" && (
        <div className="value">
          <span className="line-name">{`${script}.luau`}</span>
          <div className="grow" />
          {!isBuiltIn(about, place.stage) && (
            <button className="action" onClick={() => send({type: "openScript", ...place})}>
              <Icon name="edit" />
              <span>Edit</span>
            </button>
          )}
          <button className="tool-button" onClick={() => send({type: "setScript", name: ""})}>
            <Icon name="remove" color={COLORS.remove} />
          </button>
        </div>
      )}
      {own !== undefined && (
        <>
          <PropertyRows
            properties={own.properties}
            values={scriptValues}
            onChange={(name, value) => send({type: "setScriptValue", name, value})}
          />
          <ScriptLinks object={object} script={own} send={send} />
        </>
      )}
      <div className="actions">
        {script === "" && (
          <button className="action primary" onClick={() => send({type: "newScript"})}>
            <Icon name="script" color={COLORS.white} />
            <span>New script</span>
          </button>
        )}
        {behaviors.length > 0 && (
          <Picker
            value="Give it a behavior"
            chosen={script}
            options={behaviors}
            onPick={(name) => send({type: "setScript", name})}
          />
        )}
        {actor !== PLAYER && object.kind !== "model" && (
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
