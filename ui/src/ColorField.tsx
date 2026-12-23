import {useState} from "react";

import {type Hsv, isColor, toColor, toHsv} from "./colors";
import Slider from "./Slider";
import TextField from "./TextField";

interface Props {
  label: string;
  value: string;
  onChange: (value: string, live: boolean) => void;
}

const PARTS: [keyof Hsv, string][] = [
  ["hue", "Color"],
  ["saturation", "Strength"],
  ["value", "Brightness"],
];

export default function ColorField({label, value, onChange}: Props) {
  const [mixed, setMixed] = useState<Hsv | null>(null);
  const shown = mixed !== null && toColor(mixed) === value ? mixed : toHsv(value);

  return (
    <>
      <div className="value">
        <span className="label">{label}</span>
        <div
          className="swatch wide"
          style={{background: value}}
          onClick={() => setMixed(mixed === null ? toHsv(value) : null)}
        />
        <TextField
          value={value}
          onCommit={(text) => {
            const typed = text.trim().toLowerCase();
            if (isColor(typed)) onChange(typed, false);
          }}
        />
      </div>
      {mixed !== null &&
        PARTS.map(([part, title]) => (
          <div key={part} className="value">
            <span className="label quiet">{title}</span>
            <Slider
              share={shown[part]}
              width={150}
              onChange={(share, live) => {
                const next = {...shown, [part]: share};
                setMixed(next);
                onChange(toColor(next), live);
              }}
            />
          </div>
        ))}
    </>
  );
}
