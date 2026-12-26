import Section from "../controls/Section";
import type {Send} from "../state/protocol";
import ObjectLine from "./ObjectLine";
import PickObject from "./PickObject";

interface Props {
  id: number;
  sources: number[];
  send: Send;
}

export default function Connections({id, sources, send}: Props) {
  const connect = (next: number[]) => send({type: "connect", id, sources: next});
  return (
    <Section title="Turned on by">
      {sources.map((source) => (
        <ObjectLine key={source} id={source} send={send} onRemove={() => connect(sources.filter((one) => one !== source))} />
      ))}
      {sources.length > 1 && <span className="quiet">All of them have to be on</span>}
      <PickObject
        owner={id}
        name="source"
        title="Connect a switch, torch or enemy"
        command={(picked) => ({type: "connect", id, sources: [...sources.filter((one) => one !== picked.id), picked.id]})}
      />
    </Section>
  );
}
