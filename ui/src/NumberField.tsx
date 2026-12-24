import {followPointer} from "./drag";
import TextField from "./TextField";

interface Props {
  axis: "x" | "y" | "z";
  value: number;
  step: number;
  onChange: (value: number, preview: boolean) => void;
}

const rounded = (value: number) => Math.round(value * 100) / 100;

export default function NumberField({axis, value, step, onChange}: Props) {
  return (
    <div className="number">
      <div
        className={`axis axis-${axis}`}
        onPointerDown={(event) => {
          let latest = value;
          let moved = false;
          followPointer(
            event,
            (dx) => {
              moved = moved || dx !== 0;
              latest = value + dx * step;
              if (moved) onChange(latest, true);
            },
            () => {
              if (moved) onChange(latest, false);
            },
          );
        }}
      >
        <span>{axis.toUpperCase()}</span>
      </div>
      <TextField
        value={String(rounded(value))}
        onCommit={(text) => {
          const typed = Number(text);
          if (text.trim() !== "" && Number.isFinite(typed)) onChange(typed, false);
        }}
      />
    </div>
  );
}
