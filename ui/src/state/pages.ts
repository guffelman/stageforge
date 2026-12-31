import {useEffect, useRef} from "react";

import type {Rows} from "../controls/rows";
import type {Json, PageRows, Send} from "./protocol";
import {dropPage, useLatest} from "./store";

const STEP = 100;
const AROUND = 1;
const AT_FIRST = 200;

export function usePages<Name extends keyof PageRows>(list: Name, query: Json, send: Send, open = true): Rows<PageRows[Name]> & {ready: boolean} {
  const page = useLatest("pages")[list];
  const asked = useRef({from: 0, count: AT_FIRST});
  const key = JSON.stringify(query);
  const ask = () => send({type: "page", list, query, ...asked.current});
  useEffect(() => {
    if (!open) return;
    asked.current = {from: 0, count: AT_FIRST};
    ask();
  }, [list, key, open]);
  useEffect(() => {
    if (!open) return;
    return () => {
      send({type: "closePage", list});
      dropPage(list);
    };
  }, [list, open]);
  const rows = (page?.rows ?? []) as PageRows[Name][];
  const start = page?.from ?? 0;
  return {
    ready: page !== undefined,
    total: page?.total ?? 0,
    at: (index) => rows[index - start],
    want: (first, last) => {
      const from = Math.max(0, (Math.floor(first / STEP) - AROUND) * STEP);
      const count = Math.min((Math.ceil(last / STEP) + AROUND) * STEP - from, 4 * STEP);
      if (from === asked.current.from && count <= asked.current.count) return;
      asked.current = {from, count};
      ask();
    },
  };
}
