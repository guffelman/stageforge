import {useState} from "react";

import {type Hsv, isColor, toColor, toHsv} from "./colors";
import Row from "./Row";
import Slider from "./Slider";
import TextField from "./TextField";

interface Props {
  label: string;
  value: string;
  onChange: (value: string, preview: boolean) => void;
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
      <Row label={label}>
        <div className="value">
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
      </Row>
      {mixed !== null &&
        PARTS.map(([part, title]) => (
          <Row key={part} label={title}>
            <Slider
              share={shown[part]}
              onChange={(share, preview) => {
                const next = {...shown, [part]: share};
                setMixed(next);
                onChange(toColor(next), preview);
              }}
            />
          </Row>
        ))}
    </>
  );
}
