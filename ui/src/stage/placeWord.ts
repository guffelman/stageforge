import {useMemo} from "react";

import {useLatest} from "../state/store";

export interface PlaceWord {
  one: string;
  many: string;
  a: string;
  One: string;
  Many: string;
}

const capital = (word: string) => word.charAt(0).toUpperCase() + word.slice(1);

export function wordOf({one, many}: {one: string; many: string}): PlaceWord {
  return {one, many, a: `${/^[aeiou]/.test(one) ? "an" : "a"} ${one}`, One: capital(one), Many: capital(many)};
}

export function usePlaceWord(): PlaceWord {
  const {framework, frameworks} = useLatest("play");
  return useMemo(() => wordOf(frameworks.find(({id}) => id === framework)?.place ?? {one: "place", many: "places"}), [framework, frameworks]);
}
