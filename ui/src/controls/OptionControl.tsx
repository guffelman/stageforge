import {useState} from "react";

import type {GameOption, OptionValue} from "../state/protocol";
import Segments from "./Segments";
import Slider from "./Slider";
import ValueField from "./ValueField";

interface ControlProps {
  option: GameOption;
  onChange: (value: OptionValue) => void;
}

const rounded = (value: number, step: number) => Number((Math.round(value / step) * step).toFixed(4));

function Range({option: {value, unit}, least, most, step, onChange}: ControlProps & {least: number; most: number; step: number}) {
  const [dragged, setDragged] = useState<number | null>(null);
  const shown = dragged ?? Number(value);
  return (
    <>
      <Slider
        share={(shown - least) / (most - least)}
        onChange={(share, preview) => {
          const next = rounded(least + share * (most - least), step);
          setDragged(preview ? next : null);
          if (!preview) onChange(next);
        }}
      />
      <span className="amount">{`${rounded(shown, step)}${unit}`}</span>
    </>
  );
}

export default function OptionControl({option, onChange}: ControlProps) {
  const {value, choices, range} = option;
  if (range !== null) return <Range option={option} {...range} onChange={onChange} />;
  if (choices.length > 0) {
    const options = choices.map((choice) => ({key: choice.value, title: choice.label}));
    return <Segments options={options} value={value} onPick={onChange} />;
  }
  const field = <ValueField value={value} onChange={onChange} />;
  return typeof value === "boolean" ? field : <div className="option-text">{field}</div>;
}
