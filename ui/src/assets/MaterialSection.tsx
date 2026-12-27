import MaterialEffect from "./MaterialEffect";
import type {OwnMaterial, Send} from "../state/protocol";
import Section from "../controls/Section";

const MEANING = "An effect colors this material in the game, on every model that uses a material with this name";

export default function MaterialSection({materials, send}: {materials: OwnMaterial[]; send: Send}) {
  return (
    <Section title="Material effects">
      {materials.map(({name, effect}) => (
        <MaterialEffect
          key={name}
          label={name}
          effect={effect}
          onAdd={(text) => send({type: "newEffect", material: name, text})}
          send={send}
        />
      ))}
      <span className="quiet">{MEANING}</span>
    </Section>
  );
}
