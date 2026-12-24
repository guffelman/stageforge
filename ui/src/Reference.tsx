import {useMemo} from "react";

import {useFilter} from "./filter";
import FilterBar, {useFilterBar} from "./FilterBar";
import type {Actor} from "./protocol";
import {referenceNodes, referenceOf, referenceText, SHADER_REFERENCE, type Entry} from "./scriptApi";
import Tree from "./Tree";

const NO_CHOICES: never[] = [];
const NONE_MARKED = new Set<string>();

interface Props {
  shader: boolean;
  actors: Actor[];
  height: number;
  onPick: (entry: Entry) => void;
}

export default function Reference({shader, actors, height, onPick}: Props) {
  const bar = useFilterBar();
  const entries = useMemo(() => (shader ? SHADER_REFERENCE : referenceOf(actors)), [shader, actors]);
  const filter = useFilter(entries, NO_CHOICES, referenceText);
  const nodes = useMemo(() => referenceNodes(filter.shown), [filter.shown]);
  return (
    <div className="reference">
      <FilterBar hint={`Search ${entries.length} examples, functions and names`} filter={filter} bar={bar} />
      <Tree
        nodes={nodes}
        shown={null}
        marked={NONE_MARKED}
        openAll={filter.active}
        height={height - bar.height}
        onPick={({value}) => value && onPick(value)}
      />
    </div>
  );
}
