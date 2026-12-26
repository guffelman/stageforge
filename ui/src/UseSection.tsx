import Picker from "./Picker";
import type {ModelUse} from "./protocol";
import Section from "./Section";

const USES: {key: ModelUse; title: string; meaning: string}[] = [
  {key: "solid", title: "Solid", meaning: "Link stands on it and bumps into it"},
  {key: "shown", title: "Just for show", meaning: "Link walks through it"},
  {key: "water", title: "Water", meaning: "Link swims in it, from its surface down"},
  {key: "barrier", title: "Invisible barrier", meaning: "Stops Link, and only the editor shows it"},
  {key: "creature", title: "Creature or moving object", meaning: "Plays its own animations if it has any, and a script brings it to life"},
];

export default function UseSection({use, onChange}: {use: ModelUse; onChange: (use: ModelUse) => void}) {
  const chosen = USES.find(({key}) => key === use);
  return (
    <Section title="Used as">
      <Picker
        value={chosen?.title ?? use}
        chosen={use}
        options={USES}
        onPick={(key) => {
          const picked = USES.find((one) => one.key === key);
          if (picked !== undefined) onChange(picked.key);
        }}
      />
      <span className="quiet">{chosen?.meaning}</span>
    </Section>
  );
}
