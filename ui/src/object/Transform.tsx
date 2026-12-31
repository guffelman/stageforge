import NumberField from "../controls/NumberField";
import Row from "../controls/Row";
import Section from "../controls/Section";
import type {Edit, PlaceAxis, SceneObject, Triple} from "../state/protocol";

const AXES: PlaceAxis[] = [{name: "X", line: "x"}, {name: "Y", line: "y"}, {name: "Z", line: "z"}];
const PLAIN: Triple = [1, 1, 1];
const ROOM_METERS: Triple = [10, 5, 10];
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
  axes?: PlaceAxis[];
  shown?: (axis: number) => boolean;
  onChange: (index: number, value: number, preview: boolean) => void;
}

function TripleField({label, values, step, axes = AXES, shown = () => true, onChange}: TripleProps) {
  return (
    <Row label={label}>
      <div className="triple">
        {axes.map(({name, line}, index) =>
          shown(index) ? (
            <NumberField
              key={line}
              axis={line}
              name={name}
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
  const {position, axes, angle, scale, isRoom} = object;
  const unit = isRoom ? ROOM_METERS : PLAIN;
  return (
    <Section title="Transform">
      <TripleField
        label="Position"
        values={position}
        axes={axes}
        step={2}
        onChange={(index, value, preview) => edit({position: withAxis(position, index, value), preview})}
      />
      {object.kind !== "pathPoint" && (
        <TripleField
          label="Facing"
          values={[angle[0] / UNITS_PER_DEGREE, angle[1] / UNITS_PER_DEGREE, angle[2] / UNITS_PER_DEGREE]}
          step={1}
          shown={(index) => isModel || AXES[index]?.line === "y"}
          onChange={(index, value, preview) => edit({angle: withAxis(angle, index, toUnits(value)), preview})}
        />
      )}
      {scale !== null && (
        <TripleField
          label={isRoom ? "Meters" : "Scale"}
          values={[scale[0] * unit[0], scale[1] * unit[1], scale[2] * unit[2]]}
          step={0.02 * unit[0]}
          onChange={(index, value, preview) =>
            edit({scale: withAxis(scale, index, value / (unit[index] ?? 1)), preview})
          }
        />
      )}
    </Section>
  );
}
