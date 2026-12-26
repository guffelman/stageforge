import {ITEM_OPTIONS} from "./settings";
import {useLatest} from "./store";

export function useItems() {
  const {items} = useLatest("items");
  return [...items.map(({number, name}) => ({key: String(number), title: name, note: "yours"})), ...ITEM_OPTIONS];
}
