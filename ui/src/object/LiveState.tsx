import {useMemo, useState} from "react";

import {matcher} from "../controls/filter";
import List from "../controls/List";
import Search from "../controls/Search";
import Section from "../controls/Section";
import TextField from "../controls/TextField";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";

const UNNAMED = /^(field_|unk|_|pad)/i;
const LIST_HEIGHT = 264;

export default function LiveState({send}: {send: Send}) {
  const {fields} = useLatest("fields");
  const [search, setSearch] = useState("");
  const shown = useMemo(() => {
    const matches = matcher(search);
    return (fields?.values ?? []).filter(({name}) => (search.trim() === "" ? !UNNAMED.test(name) : matches(name)));
  }, [fields, search]);
  if (fields === null) return null;

  return (
    <Section title="Right now">
      <span className="quiet">{fields.type}</span>
      <Search hint={`Search ${fields.values.length} values`} value={search} onChange={setSearch} />
      <List items={shown} height={LIST_HEIGHT} keyOf={({name}) => name}>
        {({name, value}) => (
          <div className="live-field">
            <span className="line-name">{name}</span>
            <TextField value={value} onCommit={(next) => send({type: "setField", name, value: next.trim()})} />
          </div>
        )}
      </List>
    </Section>
  );
}
