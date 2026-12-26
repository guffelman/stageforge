import Picker from "../controls/Picker";
import Row from "../controls/Row";
import {fileTitle} from "../courage";
import type {Command, ListedObject, ListedScript, SceneObject, ScriptLink, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {scriptOf} from "./linking";
import ObjectLine from "./ObjectLine";
import PickObject from "./PickObject";

interface Props {
  object: SceneObject;
  script: ListedScript;
  send: Send;
}

function Method({link, onPick}: {link: ScriptLink; onPick: (method: string) => void}) {
  const {stage, objects} = useLatest("scene");
  const {scripts} = useLatest("files");
  const target = objects.find(({id}) => id === link.target);
  if (target === undefined) return null;
  const methods = scriptOf(scripts, stage, target)?.methods ?? [];
  if (methods.length === 0) return <span className="quiet">It has no script with a function to call</span>;
  return (
    <Picker
      value={link.method === "" ? "Choose what to call" : fileTitle(link.method)}
      chosen={link.method}
      options={methods.map((key) => ({key, title: fileTitle(key)}))}
      onPick={onPick}
    />
  );
}

function Choose({object, name, calls, kept}: {object: SceneObject; name: string; calls: boolean; kept: ScriptLink[]}) {
  const {stage} = useLatest("scene");
  const {scripts} = useLatest("files");
  const linkTo = (picked: ListedObject): Command => {
    const method = calls ? (scriptOf(scripts, stage, picked)?.methods[0] ?? "") : "";
    return {type: "setLinks", id: object.id, links: [...kept, {name, method, target: picked.id}]};
  };
  return <PickObject owner={object.id} name={name} title="Choose an object" command={linkTo} />;
}

export default function ScriptLinks({object, script, send}: Props) {
  const {id, scriptLinks} = object;
  const save = (links: ScriptLink[]) => send({type: "setLinks", id, links});
  const remove = (link: ScriptLink) => save(scriptLinks.filter((one) => one !== link));
  return (
    <>
      {script.links.map((name) => {
        const link = scriptLinks.find((one) => one.name === name);
        return (
          <Row key={name} label={fileTitle(name)}>
            {link === undefined ? (
              <Choose object={object} name={name} calls={false} kept={scriptLinks} />
            ) : (
              <ObjectLine id={link.target} send={send} onRemove={() => remove(link)} />
            )}
          </Row>
        );
      })}
      {script.events.map((name) => (
        <Row key={name} label={`When ${fileTitle(name).toLowerCase()}`}>
          {scriptLinks
            .filter((link) => link.name === name)
            .map((link) => (
              <div key={`${link.target} ${link.method}`} className="call">
                <ObjectLine id={link.target} send={send} onRemove={() => remove(link)} />
                <Method
                  link={link}
                  onPick={(method) => save(scriptLinks.map((one) => (one === link ? {...link, method} : one)))}
                />
              </div>
            ))}
          <Choose object={object} name={name} calls kept={scriptLinks} />
        </Row>
      ))}
    </>
  );
}
