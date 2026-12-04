import { ReactNativeEngine } from "@babylonjs/react-native/ReactNativeEngine";
import { waitForReset } from "../NativeTests/react-native";
import {
  ArcRotateCamera,
  Color3,
  DirectionalLight,
  GlowLayer,
  HemisphericLight,
  MeshBuilder,
  Scene,
  ShadowGenerator,
  StandardMaterial,
  Vector3,
} from "@babylonjs/core";

async function run() {
  // Use the real BRN engine lifecycle, including its fire-and-forget resetView on dispose.
  for (let iteration = 0; iteration < 20; ++iteration) {
    nativeSmokeLog(`Engine recreation ${iteration + 1}/20`);
    const creating = ReactNativeEngine.tryCreateAsync({ aborted: false });
    nativeSmokeMountView();
    const engine = await creating;
    if (!engine || engine.getRenderWidth() !== 64 || engine.getRenderHeight() !== 64) {
      throw new Error("BRN engine initialization or render dimensions failed");
    }
    nativeSmokeLog(`Engine ${iteration + 1} initialized`);

    const scene = new Scene(engine);
    new ArcRotateCamera("camera", 0, Math.PI / 3, 5, Vector3.Zero(), scene);
    new HemisphericLight("ambient", Vector3.Up(), scene);
    const light = new DirectionalLight("sun", new Vector3(-1, -2, -1), scene);
    light.position = new Vector3(3, 6, 3);
    const box = MeshBuilder.CreateBox("box", {}, scene);
    const material = new StandardMaterial("material", scene);
    material.emissiveColor = new Color3(0.2, 0.1, 0.4);
    box.material = material;
    const ground = MeshBuilder.CreateGround("ground", { width: 4, height: 4 }, scene);
    ground.position.y = -1;
    ground.receiveShadows = true;
    new ShadowGenerator(256, light).addShadowCaster(box);
    new GlowLayer("glow", scene, { mainTextureFixedSize: 64 });

    await new Promise((resolve, reject) => {
      let frames = 0;
      engine.runRenderLoop(() => {
        try {
          // Unlike an empty RAF callback, this submits non-empty native command buffers (#773).
          scene.render();
          if (scene.isReady() && ++frames === 3) {
            engine.stopRenderLoop();
            resolve();
          }
        } catch (error) {
          engine.stopRenderLoop();
          reject(error);
        }
      });
    });

    scene.dispose();
    engine.dispose();
    nativeSmokeLog(`Engine ${iteration + 1} rendered three ready frames and disposed`);
    // Deliberately do not await resetView before creating the next engine.
  }
  await waitForReset();
}

run().then(completeNativeSmokeTest, (error) => failNativeSmokeTest(String(error.stack || error)));
