// The standalone native hosts supply the two legacy bridge calls used by BabylonModule.ts.
let lastReset = Promise.resolve();

export function waitForReset() {
  return lastReset;
}

export const NativeModules = {
  BabylonModule: {
    initialize() {
      return new Promise((resolve) => nativeSmokeInitialize(resolve));
    },
    resetView() {
      lastReset = new Promise((resolve) => nativeSmokeResetView(resolve));
      return lastReset;
    },
  },
};
