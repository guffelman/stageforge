import {useLatest} from "../state/store";

export function useMissingDisc() {
  const disc = useLatest("disc");
  const modules = useLatest("modules");
  const {framework} = useLatest("play");
  const isUsed = modules.some(({id, disc: needs}) => id === framework && needs);
  return isUsed && !disc.there ? disc : undefined;
}
