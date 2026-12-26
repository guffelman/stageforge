import {useLatest} from "../state/store";
import {EFFECT_OPTIONS} from "./effects";

export function useEffectOptions() {
  const {effects} = useLatest("effects");
  return [...effects.map(({number, name}) => ({key: String(number), title: name, note: "yours"})), ...EFFECT_OPTIONS];
}
