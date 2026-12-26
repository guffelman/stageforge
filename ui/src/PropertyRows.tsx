import {fileTitle} from "./names";
import type {OptionValue, ScriptProperty} from "./protocol";
import Row from "./Row";
import ValueField from "./ValueField";

interface Props {
  properties: ScriptProperty[];
  values: Record<string, OptionValue>;
  onChange: (name: string, value: OptionValue | null) => void;
}

export default function PropertyRows({properties, values, onChange}: Props) {
  return (
    <>
      {properties.map(({name, value: usual}) => {
        const own = values[name];
        const value = typeof own === typeof usual ? own : usual;
        const change = (next: OptionValue) => onChange(name, next === usual ? null : next);
        return (
          <Row key={name} label={fileTitle(name)}>
            <div className="value">
              <ValueField value={value} onChange={change} />
              {value !== usual && (
                <button className="link" onClick={() => change(usual)}>
                  Reset
                </button>
              )}
            </div>
          </Row>
        );
      })}
    </>
  );
}
