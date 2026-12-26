import Picker from "../controls/Picker";
import Section from "../controls/Section";
import {HERO} from "../courage";
import type {ModelUse} from "../state/protocol";

const USES: {key: ModelUse; title: string; meaning: string}[] = [
  {key: "solid", title: "Solid", meaning: `${HERO} stands on it and bumps into it`},
  {key: "shown", title: "Just for show", meaning: `${HERO} walks through it`},
  {key: "water", title: "Water", meaning: `${HERO} swims in it, from its surface down`},
  {key: "barrier", title: "Invisible barrier", meaning: `Stops ${HERO}, and only the editor shows it`},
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
