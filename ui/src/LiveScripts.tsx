import {fileTitle} from "./names";
import type {Send} from "./protocol";
import Row from "./Row";
import Section from "./Section";
import {useLatest} from "./store";
import ValueField from "./ValueField";

export default function LiveScripts({send}: {send: Send}) {
  const {id, scripts} = useLatest("liveScripts");
  return (
    <>
      {scripts.map(({name: script, values}) => (
        <Section key={script} title={`${fileTitle(script)} right now`}>
          {values.map(({name, value, fixed}) => (
            <Row key={name} label={name}>
              {fixed ? (
                <span className="quiet">{String(value)}</span>
              ) : (
                <ValueField value={value} onChange={(next) => send({type: "setLiveValue", id, script, name, value: next})} />
              )}
            </Row>
          ))}
        </Section>
      ))}
    </>
  );
}
