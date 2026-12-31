import {COLORS} from "../controls/Icon";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Subject from "../controls/Subject";
import {objectTitle} from "../courage";
import type {SceneObject, Send} from "../state/protocol";
import PutBack from "./PutBack";
import SelectionActions from "./SelectionActions";
import Transform from "./Transform";

const NOTES: Record<string, string> = {added: "Added by you", changed: "Changed by you"};

export default function PropInspector({object, send}: {object: SceneObject; send: Send}) {
  const {id, change, facts} = object;
  return (
    <div className="inspector">
      <Subject icon="actor" color={COLORS.actor} title={objectTitle(object)} note={NOTES[change] ?? "Part of the game"}>
        <SelectionActions send={send} />
      </Subject>
      <Transform object={object} isModel edit={(next) => send({type: "edit", id, ...next})} />
      <Section title="Details">
        {change === "changed" && <PutBack ids={[id]} send={send} />}
        {facts.map(([name, value]) => (
          <Row key={name} label={name}><span className="line-name">{value}</span></Row>
        ))}
      </Section>
    </div>
  );
}
