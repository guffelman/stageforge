import Row from "../controls/Row";
import Section from "../controls/Section";
import ValueField from "../controls/ValueField";
import {fileTitle} from "../courage";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";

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
