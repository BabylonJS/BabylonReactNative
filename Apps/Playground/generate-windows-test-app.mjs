import path from "node:path";

import { generateSolution } from "./node_modules/react-native-test-app/windows/app.mjs";

// Fabric (new architecture, Win32 Composition) by default; set BABYLON_RN_WINDOWS_ARCH=paper for the legacy UWP renderer.
const useFabric = process.env.BABYLON_RN_WINDOWS_ARCH !== "paper";
const destination = path.resolve(process.argv[2] ?? "windows");
const error = await generateSolution(destination, {
    autolink: true,
    useFabric,
    useHermes: true,
    useNuGet: true,
});

if (error) {
    throw new Error(error);
}
