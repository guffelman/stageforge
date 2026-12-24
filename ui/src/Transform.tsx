import NumberField from "./NumberField";
import type {Edit, SceneObject, Triple} from "./protocol";
import Row from "./Row";
import Section from "./Section";

const AXES = ["x", "y", "z"] as const;
const UNITS_PER_DEGREE = 65536 / 360;

function withAxis(values: Triple, index: number, value: number): Triple {
  const out: Triple = [...values];
  out[index] = value;
  return out;
}

function toUnits(degrees: number): number {
  const units = Math.round(degrees * UNITS_PER_DEGREE) & 0xffff;
  return units > 0x7fff ? units - 0x10000 : units;
}

interface TripleProps {
  label: string;
  values: Triple;
  step: number;
  shown?: (axis: number) => boolean;
  onChange: (index: number, value: number, preview: boolean) => void;
}

function TripleField({label, values, step, shown = () => true, onChange}: TripleProps) {
  return (
    <Row label={label}>
      <div className="triple">
        {AXES.map((axis, index) =>
          shown(index) ? (
            <NumberField
              key={axis}
              axis={axis}
              value={values[index] ?? 0}
              step={step}
              onChange={(value, preview) => onChange(index, value, preview)}
            />
          ) : null,
        )}
      </div>
    </Row>
  );
}

interface Props {
  object: SceneObject;
  isModel: boolean;
  edit: (change: Edit) => void;
}

export default function Transform({object, isModel, edit}: Props) {
  const {position, angle, scale} = object;
  return (
    <Section title="Transform">
      <TripleField
        label="Position"
        values={position}
        step={2}
        onChange={(index, value, preview) => edit({position: withAxis(position, index, value), preview})}
      />
      {object.kind !== "pathPoint" && (
        <TripleField
          label="Facing"
          values={[angle[0] / UNITS_PER_DEGREE, angle[1] / UNITS_PER_DEGREE, angle[2] / UNITS_PER_DEGREE]}
          step={1}
          shown={(index) => isModel || AXES[index] === "y"}
          onChange={(index, value, preview) => edit({angle: withAxis(angle, index, toUnits(value)), preview})}
        />
      )}
      {scale !== null && (
        <TripleField
          label="Scale"
          values={scale}
          step={0.02}
          onChange={(index, value, preview) => edit({scale: withAxis(scale, index, value), preview})}
        />
      )}
    </Section>
  );
}
