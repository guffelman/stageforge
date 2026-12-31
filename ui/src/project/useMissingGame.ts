import {useLatest} from "../state/store";

export function useMissingGame() {
  const modules = useLatest("modules");
  const {framework} = useLatest("play");
  return modules.find(({id, state}) => id === framework && state === "missing");
}
