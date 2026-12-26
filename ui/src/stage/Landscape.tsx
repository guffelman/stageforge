import {useState} from "react";

import ListPicker from "../controls/ListPicker";
import OnOff from "../controls/OnOff";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Segments from "../controls/Segments";
import Slider from "../controls/Slider";
import type {Landform, Paint, PlantChoice, Send} from "../state/protocol";
import plantTable from "./plants.json";

interface Plants {
  title: string;
  plant: PlantChoice;
  grounds: Paint[];
  spacing: number;
  most: number;
}

const FORMS: {key: Landform; title: string}[] = [
  {key: "meadow", title: "Meadow"},
  {key: "hills", title: "Hills"},
  {key: "mountains", title: "Mountains"},
  {key: "dunes", title: "Dunes"},
  {key: "snow", title: "Snow"},
];
const HIGHEST = 2;
const PLANTS = plantTable as Plants[];
const PLANT_OPTIONS = PLANTS.map(({title}) => ({key: title, title}));

const newSeed = () => Math.floor(Math.random() * 1_000_000);
const percent = (share: number) => `${Math.round(share * 100)}%`;

export function ShapeSection({send}: {send: Send}) {
  const [form, setForm] = useState<Landform>("hills");
  const [height, setHeight] = useState(1);
  const [cliffs, setCliffs] = useState(true);
  const [seed, setSeed] = useState(newSeed);
  const shape = (change: Partial<{form: Landform; height: number; cliffs: boolean; seed: number}>, preview = false) =>
    send({type: "shapeLand", form, height, cliffs, seed, ...change, preview});
  return (
    <Section title="Make a landscape">
      <Segments
        options={FORMS}
        value={form}
        onPick={(next) => {
          setForm(next);
          shape({form: next});
        }}
      />
      <Row label="Height">
        <div className="value">
          <Slider
            share={height / HIGHEST}
            onChange={(share, preview) => {
              setHeight(share * HIGHEST);
              shape({height: share * HIGHEST}, preview);
            }}
          />
          <span className="amount">{percent(height)}</span>
        </div>
      </Row>
      <Row label="Cliffs around it">
        <OnOff
          on={cliffs}
          onChange={(on) => {
            setCliffs(on);
            shape({cliffs: on});
          }}
        />
      </Row>
      <div className="actions">
        <button
          className="action"
          onClick={() => {
            const next = newSeed();
            setSeed(next);
            shape({seed: next});
          }}
        >
          Try another
        </button>
      </div>
      <span className="quiet">Shapes all land in this stage. What stands on it moves along, and the middle stays level</span>
    </Section>
  );
}

export function PlantSection({send}: {send: Send}) {
  const [title, setTitle] = useState("Tall grass");
  const [amount, setAmount] = useState(0.7);
  const chosen = PLANTS.find((one) => one.title === title);
  if (chosen === undefined) return null;
  const {plant, grounds, spacing, most} = chosen;
  const grow = () => send({type: "plant", ...plant, grounds, spacing, most: Math.ceil(most * amount), seed: newSeed()});
  return (
    <Section title="Plants and rocks">
      <Row label="What">
        <ListPicker options={PLANT_OPTIONS} value={title} empty="" onPick={setTitle} />
      </Row>
      <Row label="How many">
        <div className="value">
          <Slider share={amount} onChange={setAmount} />
          <span className="amount">{percent(amount)}</span>
        </div>
      </Row>
      <span className="quiet">{`Only where the land is painted with ${grounds.join(", ").toLowerCase()}`}</span>
      <div className="actions">
        <button className="action primary" onClick={grow}>Scatter them</button>
        <button className="action" onClick={() => send({type: "clearPlants", ...plant})}>Remove them all</button>
      </div>
    </Section>
  );
}
