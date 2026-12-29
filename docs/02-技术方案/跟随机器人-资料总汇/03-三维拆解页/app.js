/* =============================================================================
   智能跟随搬运机器人 · 交互式结构拆解
   纯 three.js（本地 vendor/three.min.js）+ 原生 DOM；所有几何体由代码生成
   ============================================================================= */
(function () {
  'use strict';

  /* ============================ 1. 基础环境 ============================ */
  const $ = function (id) { return document.getElementById(id); };
  const host = $('scene');
  const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: false, powerPreference: 'high-performance' });
  renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
  renderer.setSize(innerWidth, innerHeight);
  renderer.outputEncoding = THREE.sRGBEncoding;
  renderer.toneMapping = THREE.ACESFilmicToneMapping;
  renderer.shadowMap.enabled = true;
  renderer.shadowMap.type = THREE.PCFSoftShadowMap;
  host.appendChild(renderer.domElement);
  const canvas = renderer.domElement;

  const scene = new THREE.Scene();
  let camera = new THREE.PerspectiveCamera(38, innerWidth / innerHeight, 0.05, 100);

  /* ============================ 2. 主题与材质 ============================ */
  const THEME = {
    dark: {
      bg: 0x060a11, fog: [0x060a11, 7, 18],
      ground: 0x0b131c, grid: 0x1b3f5c, ring: 0x1d5a74, ringOp: .5,
      hemi: [0x9dbdff, 0x0b0f16, .62], key: [0xfff4e6, 1.15],
      fill: [0x4d8dff, .34], rim: [0x2ee6d0, .36], warm: [0xff9a4d, .30],
      exposure: 1.0, env: 'dark', edgeOp: 0
    },
    light: {
      bg: 0xeef1f6, fog: [0xeef1f6, 9, 24],
      ground: 0xf2f5f9, grid: 0xcfd9e6, ring: 0xb9c8dc, ringOp: .8,
      hemi: [0xffffff, 0xdce3ec, 1.05], key: [0xffffff, 1.55],
      fill: [0x9fbfe8, .45], rim: [0xffffff, .55], warm: [0xffd9a8, .35],
      exposure: .92, env: 'light', edgeOp: .6
    }
  };
  const MAT = {
    dark: {
      sheet: { color: 0x3b4553, metalness: .10, roughness: .64 },
      alu: { color: 0x596472, metalness: .30, roughness: .52 },
      alu2: { color: 0x9aa5b3, metalness: .48, roughness: .34 },
      deck: { color: 0x232a33, metalness: .06, roughness: .82 },
      steel: { color: 0x3e4753, metalness: .50, roughness: .46 },
      dark: { color: 0x161b22, metalness: .28, roughness: .58 },
      rubber: { color: 0x13161b, metalness: .02, roughness: .95 },
      plastic: { color: 0x171c24, metalness: .10, roughness: .62 },
      pcb: { color: 0x14512f, metalness: .15, roughness: .60 },
      copper: { color: 0xc0762c, metalness: .80, roughness: .35 },
      glass: { color: 0x0d151f, metalness: .20, roughness: .08, opacity: .55 },
      led: { color: 0x0b3540, metalness: .20, roughness: .35, emissive: 0x2ee6d0, ei: .58 },
      lamp: { color: 0x2a2418, metalness: .20, roughness: .35, emissive: 0xfff0cc, ei: 1.6 },
      red: { color: 0xc0392b, metalness: .20, roughness: .45, emissive: 0x7a1408, ei: .5 },
      seal: { color: 0x0d1015, metalness: .05, roughness: .85 },
      legend: { color: 0xd8a01a, metalness: .25, roughness: .42 }
    },
    light: {
      sheet: { color: 0xe3e9f1, metalness: .06, roughness: .66 },
      alu: { color: 0xf0f4f9, metalness: .16, roughness: .48 },
      alu2: { color: 0xffffff, metalness: .22, roughness: .30 },
      deck: { color: 0xe9eef5, metalness: .08, roughness: .58 },
      steel: { color: 0xdae1ea, metalness: .34, roughness: .38 },
      dark: { color: 0xaeb8c6, metalness: .12, roughness: .62 },
      rubber: { color: 0xc6cdd8, metalness: .02, roughness: .92 },
      plastic: { color: 0xd3dae4, metalness: .04, roughness: .70 },
      pcb: { color: 0xa8c4b4, metalness: .04, roughness: .75 },
      copper: { color: 0xd8b48a, metalness: .50, roughness: .45 },
      glass: { color: 0xdce7f4, metalness: .12, roughness: .06, opacity: .38 },
      led: { color: 0x9fe9e0, metalness: .05, roughness: .40, emissive: 0x0d8f7f, ei: .38 },
      lamp: { color: 0xefe6d2, metalness: .05, roughness: .40, emissive: 0xc07a20, ei: .3 },
      red: { color: 0xdf7c6e, metalness: .10, roughness: .45 },
      seal: { color: 0xccd3dd, metalness: .05, roughness: .82 },
      legend: { color: 0xe8b53a, metalness: .12, roughness: .45 }
    }
  };

  function envTex(kind) {
    const c = document.createElement('canvas'); c.width = 512; c.height = 256;
    const g = c.getContext('2d'), lin = g.createLinearGradient(0, 0, 0, 256);
    if (kind === 'dark') {
      lin.addColorStop(0, '#233a57'); lin.addColorStop(.45, '#101a27');
      lin.addColorStop(.7, '#080d14'); lin.addColorStop(1, '#04070b');
    } else {
      lin.addColorStop(0, '#ffffff'); lin.addColorStop(.5, '#eef2f8');
      lin.addColorStop(.78, '#cfd9e6'); lin.addColorStop(1, '#a9b6c8');
    }
    g.fillStyle = lin; g.fillRect(0, 0, 512, 256);
    const boards = kind === 'dark'
      ? [[150, 54, 110, 'rgba(180,215,255,.55)'], [380, 84, 80, 'rgba(90,250,235,.32)']]
      : [[150, 50, 120, 'rgba(255,255,255,.95)'], [380, 84, 90, 'rgba(255,255,255,.8)']];
    boards.forEach(function (b) {
      const rg = g.createRadialGradient(b[0], b[1], 2, b[0], b[1], b[2]);
      rg.addColorStop(0, b[3]); rg.addColorStop(1, 'rgba(0,0,0,0)');
      g.fillStyle = rg; g.fillRect(0, 0, 512, 256);
    });
    const tex = new THREE.CanvasTexture(c);
    tex.mapping = THREE.EquirectangularReflectionMapping;
    tex.encoding = THREE.sRGBEncoding;
    const pm = new THREE.PMREMGenerator(renderer);
    const rt = pm.fromEquirectangular(tex);
    tex.dispose(); pm.dispose();
    return rt.texture;
  }
  const ENV = { dark: envTex('dark'), light: envTex('light') };

  // 程序化细节贴图：细微拉丝/颗粒，打破「纯色平面」的塑料感
  const grainTex = (function () {
    const c = document.createElement('canvas'); c.width = c.height = 256;
    const g = c.getContext('2d');
    g.fillStyle = '#d8d8d8'; g.fillRect(0, 0, 256, 256);
    const img = g.getImageData(0, 0, 256, 256), d = img.data;
    for (let y = 0; y < 256; y++) for (let x = 0; x < 256; x++) {
      const i = (y * 256 + x) * 4;
      const v = 210 + (Math.random() * 46 - 23) + (Math.sin(y * 1.7) * 6);
      d[i] = d[i + 1] = d[i + 2] = v; d[i + 3] = 255;
    }
    g.putImageData(img, 0, 0);
    const t = new THREE.CanvasTexture(c);
    t.wrapS = t.wrapT = THREE.RepeatWrapping; t.repeat.set(3, 3); t.anisotropy = 8;
    return t;
  })();

  let mats = new Map();
  function M(role) {
    if (mats.has(role)) return mats.get(role);
    const p = MAT[state.theme][role] || MAT[state.theme].sheet;
    const m = new THREE.MeshStandardMaterial({
      color: new THREE.Color(p.color).convertSRGBToLinear(), metalness: p.metalness, roughness: p.roughness
    });
    if (p.emissive !== undefined) { m.emissive = new THREE.Color(p.emissive).convertSRGBToLinear(); m.emissiveIntensity = p.ei; }
    if (p.opacity !== undefined) { m.transparent = true; m.opacity = p.opacity; }
    m.envMapIntensity = .42;
    if (p.roughness < .85 && p.metalness > .05) {
      m.roughnessMap = grainTex; m.bumpMap = grainTex; m.bumpScale = .0009;
    }
    mats.set(role, m);
    return m;
  }

  const state = { theme: 'dark', E: 0, Eto: 0, auto: false, labels: true, edge: false, sel: null, tween: 0, ortho: false, dim: false };

  /* ============================ 3. 灯光与地面 ============================ */
  const hemi = new THREE.HemisphereLight(0xffffff, 0x000000, 1); scene.add(hemi);
  const key = new THREE.DirectionalLight(0xffffff, 1);
  key.position.set(-2.2, 4.2, 2.6); key.castShadow = true;
  key.shadow.mapSize.set(2048, 2048);
  key.shadow.camera.near = .5; key.shadow.camera.far = 12;
  key.shadow.camera.left = -2.2; key.shadow.camera.right = 2.2;
  key.shadow.camera.top = 2.2; key.shadow.camera.bottom = -2.2;
  key.shadow.bias = -0.0005; key.shadow.normalBias = .012;
  scene.add(key, key.target);
  const fill = new THREE.DirectionalLight(0x4d8dff, 1); fill.position.set(3, 2.4, -2.6); scene.add(fill);
  const rim = new THREE.PointLight(0x2ee6d0, 1, 8, 2); rim.position.set(-1.6, 1.1, -1.8); scene.add(rim);
  const warm = new THREE.PointLight(0xff9a4d, 1, 6, 2); warm.position.set(1.8, .8, 1.7); scene.add(warm);

  const ground = new THREE.Group(); scene.add(ground);
  const discM = new THREE.MeshStandardMaterial({ color: 0x0b131c, metalness: .25, roughness: .8 });
  const disc = new THREE.Mesh(new THREE.CircleGeometry(26, 96), discM);
  disc.rotation.x = -Math.PI / 2; disc.receiveShadow = true; ground.add(disc);
  const grid = new THREE.GridHelper(28, 112, 0x1b3f5c, 0x122636);
  grid.material.transparent = true; grid.material.opacity = .55; grid.position.y = .003; ground.add(grid);
  const ring = new THREE.Mesh(new THREE.RingGeometry(1.30, 1.315, 96),
    new THREE.MeshBasicMaterial({ color: 0x1d5a74, transparent: true, opacity: .5, side: THREE.DoubleSide }));
  ring.rotation.x = -Math.PI / 2; ring.position.y = .004; ground.add(ring);
  const ring2 = new THREE.Mesh(new THREE.RingGeometry(1.75, 1.755, 96),
    new THREE.MeshBasicMaterial({ color: 0x1d5a74, transparent: true, opacity: .25, side: THREE.DoubleSide }));
  ring2.rotation.x = -Math.PI / 2; ring2.position.y = .004; ground.add(ring2);
  const aoCv = document.createElement('canvas'); aoCv.width = aoCv.height = 128;
  const aoG = aoCv.getContext('2d');
  const aoR = aoG.createRadialGradient(64, 64, 6, 64, 64, 62);
  aoR.addColorStop(0, 'rgba(0,0,0,.85)'); aoR.addColorStop(.45, 'rgba(0,0,0,.40)');
  aoR.addColorStop(1, 'rgba(0,0,0,0)');
  aoG.fillStyle = aoR; aoG.fillRect(0, 0, 128, 128);
  const aoTex = new THREE.CanvasTexture(aoCv);
  const ao = new THREE.Mesh(new THREE.CircleGeometry(1.02, 48),
    new THREE.MeshBasicMaterial({ map: aoTex, transparent: true, opacity: .8, depthWrite: false }));
  ao.rotation.x = -Math.PI / 2; ao.position.y = .002; ao.scale.set(1, 1.55, 1); ground.add(ao);

  /* ============================ 4. 轨道相机 ============================ */
  const cam = { th: .82, ph: .95, r: 2.98, gTh: .82, gPh: .95, gR: 2.98, tx: 0, ty: .38, tz: 0, gx: 0, gy: .38, gz: 0 };
  function camUpdate(dt) {
    const k = 1 - Math.pow(.0022, dt);
    cam.th += (cam.gTh - cam.th) * k;
    cam.ph += (cam.gPh - cam.ph) * k;
    cam.r += (cam.gR - cam.r) * k;
    cam.tx += (cam.gx - cam.tx) * k;
    cam.ty += (cam.gy - cam.ty) * k;
    cam.tz += (cam.gz - cam.tz) * k;
    const sp = Math.sin(cam.ph), cp = Math.cos(cam.ph);
    camera.position.set(
      cam.tx + cam.r * sp * Math.sin(cam.th),
      cam.ty + cam.r * cp,
      cam.tz + cam.r * sp * Math.cos(cam.th)
    );
    camera.lookAt(cam.tx, cam.ty, cam.tz);
    if (camera.isOrthographicCamera) {
      const hH = cam.r * .355, asp = innerWidth / innerHeight;
      camera.left = -hH * asp; camera.right = hH * asp; camera.top = hH; camera.bottom = -hH;
      camera.updateProjectionMatrix();
    }
  }
  let drag = null;
  canvas.addEventListener('pointerdown', function (e) {
    canvas.setPointerCapture(e.pointerId);
    drag = { x: e.clientX, y: e.clientY, b: e.button, moved: 0 };
  });
  canvas.addEventListener('pointermove', function (e) {
    if (!drag) return;
    const dx = e.clientX - drag.x, dy = e.clientY - drag.y;
    drag.x = e.clientX; drag.y = e.clientY; drag.moved += Math.abs(dx) + Math.abs(dy);
    if (drag.b === 0) {
      cam.gTh -= dx * .0065;
      cam.gPh = Math.max(.16, Math.min(1.52, cam.gPh - dy * .0055));
      cam.th = cam.gTh; cam.ph = cam.gPh; state.auto = false; $('btnAuto').classList.remove('on');
    } else {
      const s = cam.r * .0016;
      const right = new THREE.Vector3().setFromMatrixColumn(camera.matrix, 0);
      const up = new THREE.Vector3().setFromMatrixColumn(camera.matrix, 1);
      cam.gx -= right.x * dx * s - up.x * dy * s;
      cam.gy = Math.max(.05, Math.min(1.6, cam.gy + up.y * dy * s));
      cam.gz -= right.z * dx * s - up.z * dy * s;
      cam.tx = cam.gx; cam.ty = cam.gy; cam.tz = cam.gz;
    }
  });
  canvas.addEventListener('pointerup', function (e) {
    const moved = drag ? drag.moved : 99; const b = drag ? drag.b : 0;
    drag = null;
    if (moved < 6) pick(e.clientX, e.clientY, b);
  });
  canvas.addEventListener('wheel', function (e) {
    e.preventDefault();
    cam.gR = Math.max(.9, Math.min(8, cam.gR * (1 + Math.sign(e.deltaY) * .09)));
  }, { passive: false });

  /* ============================ 5. 几何工具 ============================ */
  const root = new THREE.Group(); scene.add(root);
  const parts = [];
  const byId = {};

  function edges(mesh) {
    const g = new THREE.EdgesGeometry(mesh.geometry, 28);
    const l = new THREE.LineSegments(g, edgeMat);
    l.userData.edge = true;
    mesh.add(l);
    return mesh;
  }
  const edgeMat = new THREE.LineBasicMaterial({ color: 0x0a0f16, transparent: true, opacity: 0, depthWrite: false });

  const RB = !!(THREE.RoundedBoxGeometry);
  function box(w, h, d, role, r) {
    let g;
    if (RB) {
      const mn = Math.min(w, h, d);
      const rad = Math.min(r === undefined ? mn * .16 : r, mn * .42, .0022);
      g = new THREE.RoundedBoxGeometry(w, h, d, 2, Math.max(.0002, rad));
    } else g = new THREE.BoxGeometry(w, h, d);
    const m = new THREE.Mesh(g, M(role));
    m.userData.role = role; return edges(m);
  }
  function cyl(r, h, role, seg, open) {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(r, r, h, seg || 18, 1, !!open), M(role));
    m.userData.role = role; return edges(m);
  }
  function sph(r, role, seg) {
    const m = new THREE.Mesh(new THREE.SphereGeometry(r, seg || 16, seg || 12), M(role));
    m.userData.role = role; return edges(m);
  }
  function put(o, x, y, z, rx, ry, rz) {
    o.position.set(x, y, z);
    if (rx || ry || rz) o.rotation.set(rx || 0, ry || 0, rz || 0);
    return o;
  }
  function join() {
    const g = new THREE.Group();
    for (let i = 0; i < arguments.length; i++) if (arguments[i]) g.add(arguments[i]);
    return g;
  }

/* ======================= 5b. 真实件建模库 ======================= */
  /* 参考实物：RPLIDAR S2 雷达、施耐德 XB4 急停、48V20Ah 钢壳电池包、
     8 寸轮毂电机车轮、FOC 驱动器、DW3000 基站、花纹铝板 —— 全部按实物比例与分件重建 */

  function cvTex(w, h, draw) {
    const c = document.createElement('canvas'); c.width = w; c.height = h;
    draw(c.getContext('2d'), w, h);
    const t = new THREE.CanvasTexture(c);
    t.encoding = THREE.sRGBEncoding; t.anisotropy = 8;
    return t;
  }
  function decal(w, h, tex, op) {
    const m = new THREE.Mesh(new THREE.PlaneGeometry(w, h),
      new THREE.MeshStandardMaterial({ map: tex, transparent: !!op, opacity: op || 1, roughness: .55, metalness: .02 }));
    m.userData.role = 'sticker';
    return m;
  }
  /* 真实 CAD 网格加载（与 d405 同一套流程）：
     从 window.ASSETS[key] 取 base64 二进制 STL，STLLoader 解析后包围盒居中、按指定边归一化；
     资源缺失 / 解析失败返回 null，builder 继续走程序化兜底。
     opts: size 目标最大边(m)；axis 按指定轴归一化('x'/'y'/'z')，缺省取最大边；role 材质；rot 欧拉角 [rx,ry,rz] */
  function loadRealMesh(key, opts) {
    opts = opts || {};
    if (!window.ASSETS || !window.ASSETS[key] || !THREE.STLLoader) return null;
    try {
      const bin = atob(window.ASSETS[key]);
      const buf = new Uint8Array(bin.length);
      for (let i = 0; i < bin.length; i++) buf[i] = bin.charCodeAt(i);
      const geo = new THREE.STLLoader().parse(buf.buffer);
      geo.computeBoundingBox();
      const bb = geo.boundingBox, sz = new THREE.Vector3(), c = new THREE.Vector3();
      bb.getSize(sz); bb.getCenter(c);
      geo.translate(-c.x, -c.y, -c.z);
      const target = opts.size || .08;
      const k = opts.axis != null ? target / sz[opts.axis] : target / Math.max(sz.x, sz.y, sz.z);
      geo.scale(k, k, k);
      geo.computeVertexNormals();
      const mesh = new THREE.Mesh(geo, M(opts.role || 'dark'));
      mesh.userData.role = opts.role || 'dark';
      if (opts.rot) mesh.rotation.set(opts.rot[0] || 0, opts.rot[1] || 0, opts.rot[2] || 0);
      mesh.castShadow = mesh.receiveShadow = true;
      return mesh;
    } catch (e) { return null; }
  }
  /* 用基向量把盒子贴到回转体表面的某角度上 */
  function onRadial(o, a, R, y) {
    const u = new THREE.Vector3(Math.cos(a), 0, Math.sin(a));
    const t = new THREE.Vector3(-Math.sin(a), 0, Math.cos(a));
    o.quaternion.setFromRotationMatrix(new THREE.Matrix4().makeBasis(t, new THREE.Vector3(0, 1, 0), u));
    o.position.set(u.x * R, y || 0, u.z * R);
    return o;
  }
  function screwHead(r, role) {
    const g = join(cyl(r, r * .55, role || 'alu2', 12));
    g.add(put(cyl(r * .62, r * .12, 'dark', 6), 0, r * .30, 0));
    return g;
  }

  /* --- 车轮：轮胎（Lathe 断面 + 胎纹块 + 沟槽）+ 轮毂（辐板 + 螺栓 + 气门嘴）--- */
  function mkTire() {
    const g = new THREE.Group();
    const P = [[.076, -.0475], [.082, -.0475], [.099, -.0452], [.112, -.0396], [.1205, -.0300],
               [.1245, -.0155], [.1245, .0155], [.1205, .0300], [.112, .0396], [.099, .0452],
               [.082, .0475], [.076, .0475]];
    const vs = P.map(function (p) { return new THREE.Vector2(p[0], p[1]); });
    const lat = new THREE.Mesh(new THREE.LatheGeometry(vs, 64), M('rubber'));
    lat.userData.role = 'rubber'; lat.castShadow = lat.receiveShadow = true;
    g.add(lat);
    /* 三条纵向沟槽 */
    [-.021, .021].forEach(function (y) {
      const t = new THREE.Mesh(new THREE.TorusGeometry(.1226, .0028, 8, 64), M('rubber'));
      t.rotation.x = Math.PI / 2; t.position.y = y; g.add(t);
    });
    /* 26 块胎纹 */
    for (let i = 0; i < 40; i++) {
      const a = i / 40 * Math.PI * 2;
      [-.013, .013].forEach(function (yy) {
        const b = box(.0110, .0016, .007, 'rubber');
        onRadial(b, a, .1242, yy);
        g.add(b);
      });
    }
    /* 胎侧模压环 */
    [-.0455, .0455].forEach(function (y) {
      const t = new THREE.Mesh(new THREE.TorusGeometry(.086, .0035, 6, 48), M('rubber'));
      t.rotation.x = Math.PI / 2; t.position.y = y; g.add(t);
    });
    /* 气门嘴 */
    g.add(put(cyl(.0042, .014, 'alu2', 10), .0, 0, .066, Math.PI / 2, 0, 0));
    return g;
  }
  function mkHub() {
    const g = new THREE.Group();
    const real = loadRealMesh('hubMotor', { size: .143, role: 'alu' });
    if (real) { g.add(real); g.userData.realMesh = true; return g; }
    const disc = cyl(.0715, .086, 'alu', 40); g.add(disc);
    g.add(put(cyl(.0585, .004, 'dark', 40), 0, .045, 0));
    /* 端面 5 条辐板 */
    for (let i = 0; i < 5; i++) {
      const a = i / 5 * Math.PI * 2;
      const s = box(.030, .006, .040, 'alu');
      s.position.set(Math.cos(a) * .034, .045, Math.sin(a) * .034);
      s.rotation.y = -a; g.add(s);
    }
    /* 5 颗 M6 螺栓 */
    for (let i = 0; i < 5; i++) {
      const a = i / 5 * Math.PI * 2 + .3;
      g.add(put(screwHead(.0058), Math.cos(a) * .050, .049, Math.sin(a) * .050));
    }
    /* 中心盖 + 商标贴 */
    g.add(put(cyl(.026, .010, 'alu2', 28), 0, .049, 0));
    const logo = decal(.034, .034, cvTex(128, 128, function (x) {
      x.fillStyle = '#20262e'; x.beginPath(); x.arc(64, 64, 62, 0, 7); x.fill();
      x.fillStyle = '#8fe9dd'; x.font = 'bold 54px sans-serif'; x.textAlign = 'center';
      x.fillText('FB', 64, 84);
    }));
    logo.rotation.x = -Math.PI / 2; logo.position.y = .0545; g.add(logo);
    return g;
  }

  /* --- 电池包：钢壳 + 折边 + 提手 + 端子 + 安德森接头 + 铭牌 + 泄压阀 --- */
  function mkBattery() {
    const g = new THREE.Group();
    const real = loadRealMesh('battery', { size: .40, role: 'dark' });
    if (real) { g.add(real); g.userData.realMesh = true; return g; }
    g.add(box(.40, .170, .30, 'dark'));
    /* 上下折边 */
    g.add(put(box(.408, .012, .308, 'dark'), 0, .082, 0));
    g.add(put(box(.408, .012, .308, 'dark'), 0, -.082, 0));
    /* 竖向加强筋 */
    [-1, 1].forEach(function (s) {
      g.add(put(box(.006, .150, .006, 'dark'), s * .197, 0, .085));
      g.add(put(box(.006, .150, .006, 'dark'), s * .197, 0, -.085));
    });
    /* 前端面铭牌 */
    const lab = decal(.235, .135, cvTex(512, 300, function (x) {
      x.fillStyle = '#e9edf2'; x.fillRect(0, 0, 512, 300);
      x.fillStyle = '#c9d2dc'; x.fillRect(0, 0, 512, 8); x.fillRect(0, 292, 512, 8);
      x.fillStyle = '#1b2430'; x.font = 'bold 40px "Microsoft YaHei",sans-serif';
      x.fillText('磷酸铁锂动力电池', 24, 62);
      x.font = 'bold 64px monospace'; x.fillText('48V 20Ah', 24, 132);
      x.font = '26px monospace'; x.fillStyle = '#33455a';
      x.fillText('LiFePO4  16S1P  960Wh', 24, 176);
      x.fillText('充电 54.6V / 10A   放电 30A', 24, 212);
      x.fillStyle = '#b3261e'; x.font = 'bold 24px monospace';
      x.fillText('严禁短路 · 禁止拆解', 24, 258);
      x.strokeStyle = '#8b95a3'; x.lineWidth = 2; x.strokeRect(16, 12, 480, 276);
    }));
    lab.position.set(0, 0, .1515); g.add(lab);
    /* 端子 */
    g.add(put(cyl(.011, .026, 'copper', 14), -.055, .095, .02));
    g.add(put(cyl(.011, .026, 'copper', 14), .055, .095, .02));
    g.add(put(cyl(.013, .008, 'red', 14), -.055, .112, .02));
    g.add(put(cyl(.013, .008, 'dark', 14), .055, .112, .02));
    /* 安德森插头 + 保险座 */
    g.add(put(box(.034, .020, .026, 'plastic'), -.115, .085, .01));
    g.add(put(box(.028, .018, .024, 'plastic'), .118, .085, .01));
    /* 两端提手 */
    [-1, 1].forEach(function (s) {
      const h = new THREE.Mesh(new THREE.TorusGeometry(.028, .0045, 8, 20, Math.PI), M('steel'));
      h.rotation.x = -Math.PI / 2; h.rotation.z = s > 0 ? 0 : Math.PI;
      h.position.set(s * .16, .090, 0); g.add(h);
    });
    /* 泄压阀 + 电量指示 */
    g.add(put(cyl(.008, .010, 'alu2', 14), .0, .088, -.09));
    g.add(put(box(.030, .010, .004, 'led'), .155, .045, -.1515));
    return g;
  }

  /* --- 2D 雷达：底座 + 旋转头 + 光学窗口 + 顶盖 + 出线 --- */
  function mkLidar() {
    const g = new THREE.Group();
    /* 真实网格朝向以自带 STL 为准：若装入后轴向/正反不对，调 opts.rot（欧拉角，弧度） */
    const real = loadRealMesh('lidar', { size: .084, role: 'dark' });
    if (real) { g.add(real); g.userData.realMesh = true; return g; }
    g.add(put(cyl(.042, .010, 'dark', 36), 0, -.014, 0));          /* 底座 */
    g.add(put(cyl(.0405, .004, 'alu', 36), 0, -.007, 0));          /* 中环 */
    g.add(put(cyl(.033, .018, 'dark', 36), 0, .004, 0));           /* 旋转头 */
    const win = new THREE.Mesh(new THREE.CylinderGeometry(.0336, .0336, .012, 36, 1, true), M('glass'));
    win.userData.role = 'glass'; win.position.y = .004; g.add(win);
    g.add(put(cyl(.030, .005, 'alu2', 36), 0, .0155, 0));          /* 顶盖 */
    g.add(put(cyl(.006, .003, 'led', 12), .014, .0185, 0));        /* 指示灯 */
    /* 三颗安装螺钉 */
    for (let i = 0; i < 3; i++) {
      const a = i / 3 * Math.PI * 2 + .5;
      g.add(put(screwHead(.0042), Math.cos(a) * .036, -.018, Math.sin(a) * .036));
    }
    /* 出线 + 航插 */
    g.add(put(cyl(.005, .020, 'dark', 10), -.020, -.026, -.028, .5, .3, 0));
    g.add(put(box(.016, .010, .012, 'plastic'), -.028, -.036, -.038));
    return g;
  }

  /* --- 深度相机：铝壳 + 双 IR + RGB + 点阵投射器 --- */
  function mkCam() {
    /* 真实 CAD 网格：Intel RealSense D405（realsense-ros 官方 mesh，STL 内嵌 base64） */
    const g = new THREE.Group();
    if (location.search.indexOf('camdbg') >= 0) document.title = 'MKCAM A=' + (!!window.ASSETS) + ' d405=' + (window.ASSETS && !!window.ASSETS.d405) + ' L=' + (!!THREE.STLLoader);
    let real = null;
    try {
      if (window.ASSETS && window.ASSETS.d405 && THREE.STLLoader) {
        const bin = atob(window.ASSETS.d405);
        const buf = new Uint8Array(bin.length);
        for (let i = 0; i < bin.length; i++) buf[i] = bin.charCodeAt(i);
        const geo = new THREE.STLLoader().parse(buf.buffer);
        geo.computeBoundingBox();
        const bb = geo.boundingBox;
        const sz = new THREE.Vector3(); bb.getSize(sz);
        const c = new THREE.Vector3(); bb.getCenter(c);
        geo.translate(-c.x, -c.y, -c.z);
        const k = .092 / Math.max(sz.x, sz.y, sz.z);
        geo.scale(k, k, k);
        geo.computeVertexNormals();
        real = new THREE.Mesh(geo, M('dark'));
        real.rotation.set(0, Math.PI, 0);   /* CAD 原始朝向：+Z 为镜头面，转 180° 朝出窗方向 */
        real.userData.role = 'dark';
        g.add(real);
        window.CAM_INFO = { mm: sz.toArray().map(function (v) { return Math.round(v * 1000); }) };
        if (location.search.indexOf('camdbg') >= 0) document.title = 'CAM ' + JSON.stringify(window.CAM_INFO);
      }
    } catch (e) {
      real = null;
      if (location.search.indexOf('camdbg') >= 0) document.title = 'CAMERR ' + e.message + ' | A=' + (!!window.ASSETS) + ' L=' + (!!THREE.STLLoader);
    }
    if (!real) {
      g.add(box(.092, .028, .026, 'dark'));
      g.add(put(box(.080, .020, .003, 'glass'), 0, 0, .0142));
      [-.028, .028].forEach(function (x) {
        g.add(put(cyl(.0062, .004, 'dark', 16), x, 0, .0142, Math.PI / 2, 0, 0));
        g.add(put(cyl(.0042, .002, 'lamp', 16), x, 0, .0162, Math.PI / 2, 0, 0));
      });
      g.add(put(cyl(.0074, .005, 'dark', 18), 0, .001, .0142, Math.PI / 2, 0, 0));
    }
    g.add(put(box(.104, .006, .034, 'alu'), 0, -.019, 0));   /* 支架 */
    return g;
  }

  /* --- UWB 基站：陶瓷天线 + 屏蔽罩 + 排针 --- */
  function mkUwb() {
    const g = new THREE.Group();
    g.add(box(.046, .030, .006, 'pcb'));
    g.add(put(box(.020, .016, .003, 'alu2'), -.010, .003, .004));   /* 陶瓷天线 */
    g.add(put(box(.017, .011, .0035, 'alu'), .012, 0, .004));       /* 屏蔽罩 */
    g.add(put(box(.012, .004, .004, 'plastic'), .012, -.012, .004));/* 排针座 */
    for (let i = 0; i < 4; i++) {
      g.add(put(screwHead(.0032), (i % 2 ? .018 : -.018), (i < 2 ? .011 : -.011), .004));
    }
    return g;
  }

  /* --- 急停：金属 bezel + 红色蘑菇头（带下切）+ 黄色铭牌环 + 触点块 --- */
  function mkEstop() {
    const g = new THREE.Group();
    /* 二进制 STL 无分件色：整件走单一材质；红蘑菇头/黄铭牌需分件 STL 或贴图区分 */
    const real = loadRealMesh('estop', { size: .068, role: 'dark' });
    if (real) { g.add(real); g.userData.realMesh = true; return g; }
    g.add(put(cyl(.034, .004, 'legend', 32), 0, -.012, 0));        /* 黄色铭牌 */
    g.add(put(cyl(.030, .010, 'alu2', 32), 0, -.005, 0));          /* 金属 bezel */
    g.add(put(cyl(.026, .012, 'dark', 32), 0, .006, 0));           /* 颈部 */
    const prof = [[.0001, .011], [.016, .011], [.0205, .014], [.0215, .019],
                  [.0205, .024], [.016, .0265], [.009, .0275], [.0001, .0275]];
    const cap = new THREE.Mesh(new THREE.LatheGeometry(prof.map(function (p) {
      return new THREE.Vector2(p[0], p[1]);
    }), 32), M('red'));
    cap.userData.role = 'red'; g.add(cap);
    /* 背面触点块 */
    g.add(put(box(.030, .026, .022, 'plastic'), 0, -.030, 0));
    g.add(put(box(.010, .006, .008, 'copper'), 0, -.044, .004));
    return g;
  }

  /* --- FOC 驱动器：板 + 鳍片 + 电容 + 端子 + 插座 --- */
  function mkDriver() {
    const g = new THREE.Group();
    g.add(box(.092, .008, .072, 'pcb'));
    /* 功率管 + 散热鳍 */
    for (let i = 0; i < 6; i++) {
      g.add(put(box(.004, .020, .030, 'alu2'), -.030 + i * .012, .014, -.014));
    }
    g.add(put(box(.086, .004, .034, 'alu'), -.002, .004, -.014));
    /* 电解电容 */
    [-.032, -.022].forEach(function (x) {
      g.add(put(cyl(.0065, .018, 'dark', 14), x, .012, .022));
      g.add(put(cyl(.0068, .001, 'alu2', 14), x, .0215, .022));
    });
    /* 接线端子（三相加电源） */
    g.add(put(box(.040, .012, .014, 'plastic'), .026, .010, .026));
    for (let i = 0; i < 4; i++) g.add(put(screwHead(.0035), .010 + i * .0105, .017, .026));
    /* 霍尔/编码器插座 */
    g.add(put(box(.016, .008, .010, 'plastic'), -.036, .008, .030));
    return g;
  }

  /* --- 前脸传感面板：壳体 + 视窗凹槽 + 密封圈 + 四颗手拧螺钉 --- */
  function mkPanel() {
    const g = new THREE.Group();
    g.add(box(.74, .090, .090, 'plastic'));
    g.add(put(box(.706, .012, .006, 'dark'), 0, .012, .0445));      /* 视窗凹槽 */
    g.add(put(box(.740, .006, .094, 'seal'), 0, -.045, 0));         /* 密封圈 */
    [[-.345, .030], [.345, .030], [-.345, -.030], [.345, -.030]].forEach(function (p) {
      g.add(put(screwHead(.009, 'alu2'), p[0], p[1], .0455));
    });
    /* 端面散热格栅 */
    for (let i = 0; i < 5; i++) g.add(put(box(.070, .006, .004, 'dark'), 0, -.030 + i * .012, -.0455));
    return g;
  }

  /* --- 花纹铝板台面 --- */
  function mkDeck() {
    const g = new THREE.Group();
    const body = box(.74, .012, 1.20, 'deck'); g.add(body);
    const tex = cvTex(256, 256, function (x) {
      x.fillStyle = '#2b333d'; x.fillRect(0, 0, 256, 256);
      x.strokeStyle = '#333c47'; x.lineWidth = 2;
      for (let i = -256; i < 512; i += 32) {
        x.beginPath(); x.moveTo(i, 0); x.lineTo(i + 256, 256); x.stroke();
        x.beginPath(); x.moveTo(i, 256); x.lineTo(i + 256, 0); x.stroke();
      }
      x.fillStyle = '#3d4753';
      for (let a = 0; a < 8; a++) for (let b = 0; b < 8; b++) {
        x.save(); x.translate(a * 32 + 16, b * 32 + 16); x.rotate(Math.PI / 4);
        x.fillRect(-5, -5, 10, 10); x.restore();
      }
    });
    tex.wrapS = tex.wrapT = THREE.RepeatWrapping; tex.repeat.set(5, 8);
    const top = new THREE.Mesh(new THREE.PlaneGeometry(.735, 1.195),
      new THREE.MeshStandardMaterial({ map: tex, roughness: .78, metalness: .18 }));
    top.rotation.x = -Math.PI / 2; top.position.y = .0062; g.add(top);
    /* 四周包边 */
    [[0, .0062, .6015, .740, .004, .006], [0, .0062, -.6015, .740, .004, .006],
     [.3715, .0062, 0, .006, .004, 1.200], [-.3715, .0062, 0, .006, .004, 1.200]].forEach(function (e) {
      g.add(put(box(e[3], e[4], e[5], 'alu'), e[0], e[1], e[2]));
    });
    return g;
  }

  const KV = {};   // 部件详细参数
  function reg(id, name, cat, spec, obj, dir, dist, extra) {
    const p = {
      id: id, name: name, cat: cat, spec: spec, obj: obj,
      home: obj.position.clone(), dir: dir, dist: dist,
      kv: (extra && extra.kv) || [['规格', spec], ['所属系统', cat]],
      desc: (extra && extra.desc) || ''
    };
    p.label = !!(extra && extra.label);
    obj.userData.pid = id;
    obj.traverse(function (o) { if (o.isMesh) { o.castShadow = true; o.receiveShadow = true; o.userData.pid = id; } });
    root.add(obj); parts.push(p); byId[id] = p;
    return p;
  }

  /* ============================ 6. 建模 ============================ */
  const W = { x: .355, z: .44, r: .125, w: .095 };
  const DECK_Y = .318;

  /* 6.1 车架 */
  reg('0', '车架底板', '车架结构', '780×1260×3 冷轧钢板',
    put(box(.78, .03, 1.26, 'sheet'), 0, .285, 0), [0, 1, 0], .34, {
      label: true,
      kv: [['材质', 'SPCC 3.0 mm 折弯'], ['尺寸', '780 × 1260 mm'], ['表面', '喷塑 RAL 7016'],
           ['承重', '≤ 200 kg 均布（V3 300 kg）'], ['轴荷 空载', '前 46% / 后 54%'], ['轴荷 满载 200 kg', '前 42% / 后 58%'],
           ['最小离地间隙', '85 mm（纵梁下缘）'], ['接近角 / 离去角', '18° / 16°'], ['越障 / 越沟', '100 mm / 200 mm']],
      desc: '整车主结构面，四周折边提高抗扭刚度；与两根纵梁、三根横梁焊接成笼式底盘。轴荷按电池（后置 9.6 kg）与前脸传感面板、驱动器的实际质心配平，满载时后轴增载 4 个百分点，仍在前轮附着极限内。'
    });
  [[-1, '左'], [1, '右']].forEach(function (s, i) {
    reg(String(1 + i), s[1] + '纵梁', '车架结构', '6061 铝型材 50×100',
      put(box(.05, .10, 1.16, 'alu'), s[0] * .33, .205, 0), [s[0], .2, 0], .30, {
        kv: [['材质', '6061-T6 铝型材'], ['截面', '50 × 100 mm'], ['长度', '1160 mm']],
        desc: '主承力梁，前后轮架直接与之连接，传递垂向载荷与制动扭矩。'
      });
  });
  [['前横梁', .50, '3'], ['中横梁', 0, '4'], ['后横梁', -.50, '5']].forEach(function (c) {
    reg(c[2], c[0], '车架结构', '6061 铝 70×50',
      put(box(.70, .07, .05, 'alu'), 0, .19, c[1]), [0, .2, c[1] > 0 ? 1 : c[1] < 0 ? -1 : 0], .26, {
        kv: [['材质', '6061-T6'], ['截面', '70 × 50 mm'], ['长度', '700 mm']],
        desc: '横向连接两纵梁，抑制扭转，兼作电池托架与线束固定点。'
      });
  });
  [['6', '前左', -1, 1], ['7', '前右', 1, 1], ['8', '后左', -1, -1], ['9', '后右', 1, -1]].forEach(function (c) {
    reg(c[0], '轮架 ' + c[1], '车架结构', 'Q235 折弯件 6mm',
      put(box(.06, .12, .15, 'steel'), c[2] * .315, .185, c[3] * .44), [c[2], -.1, c[3] * .4], .22, {
        kv: [['材质', 'Q235 6 mm'], ['连接', '纵梁 M8×2 + 轮轴 M14'], ['调整', '8 mm 微沉垫片'],
             ['悬挂', '上下各 1 块 φ40 丁腈橡胶减震垫'], ['隔振', '10–50 Hz 传递率 ≤ 0.6']],
        desc: '悬挂与轮轴的安装基座：轮架与纵梁之间夹 2 块橡胶减震垫，衰减地砖、路缘冲击，保护轮毂电机与前脸视窗内的雷达；另有 8 mm 微沉垫片实现四轮静态载荷均衡。'
      });
  });

  /* 6.2 载货平台与围栏 */
  reg('10', '载货平板', '载货人机', '740×1200 花纹铝板 3mm',
    put(mkDeck(), 0, DECK_Y, 0), [0, 1, 0], .40, {
      label: true,
      kv: [['板面', '740 × 1200 mm'], ['材质', '5052 花纹铝板 3 mm'], ['表面', '喷塑 RAL 7016 + 橡胶垫'], ['载重', '200 kg 均布']],
      desc: '可拆装货台，四角压在称重传感器上；板面花纹与四周围边防止货物滑动。'
    });
  const postX = .34, postZ = .52;
  [[-1, -1, '11'], [1, -1, '12'], [-1, 1, '13'], [1, 1, '14']].forEach(function (c, i) {
    reg(c[2], '围栏立柱 ' + (i + 1), '载货人机', 'φ32 × 2 钢管',
      put(cyl(.016, .19, 'steel'), c[0] * postX, DECK_Y + .085, c[1] * postZ), [c[0], .45, c[1]], .30, {
        kv: [['材质', 'Q235 焊管 φ32×2'], ['高度', '170 mm（半高，便于侧向取放）'], ['表面', '喷塑 + 防撞条']],
        desc: '半高围栏四角立柱：只做货物防滑出的挡边，不遮挡侧向视野，也不妨碍从两侧直接搬货；可整体拆卸以便超宽货物装载。'
      });
  });
  [['左围栏上杆', -postX, .488, 0, 'z', 1.04, '15'], ['右围栏上杆', postX, .488, 0, 'z', 1.04, '16'],
   ['后围栏上杆', 0, .488, -postZ, 'x', .68, '17'], ['左围栏中杆', -postX, .405, 0, 'z', 1.04, '18'],
   ['右围栏中杆', postX, .405, 0, 'z', 1.04, '19'], ['后围栏中杆', 0, .405, -postZ, 'x', .68, '20']
  ].forEach(function (r) {
    const m = cyl(.014, r[5], 'steel', 14);
    if (r[4] === 'z') put(m, r[1], r[2], r[3], Math.PI / 2, 0, 0);
    else put(m, r[1], r[2], r[3], 0, 0, Math.PI / 2);
    reg(r[6], r[0], '载货人机', 'φ28 × 1.5 钢管', m,
      [r[4] === 'x' ? 0 : (r[1] > 0 ? 1 : -1), .5, r[4] === 'z' ? 0 : -1], .34, {
        kv: [['材质', 'Q235 φ28×1.5'], ['长度', (r[5] * 1000).toFixed(0) + ' mm']],
        desc: '横向护栏，防止货物在加减速时滑出；上杆兼作绑带挂点。'
      });
  });
  [[-1, '21', '左'], [1, '22', '右']].forEach(function (s) {
    reg(s[1], s[2] + '急停立柱', '载货人机', 'φ30 × 2 钢管 / 垂直',
      put(join(cyl(.015, .30, 'steel', 14), put(box(.052, .05, .012, 'alu2'), 0, .155, 0, -.45, 0, 0)),
        s[0] * .30, .468, -.545, 0, 0, 0), [s[0] * .5, .65, -.55], .34, {
        kv: [['材质', 'Q235 φ30×2'], ['高度', '300 mm（按钮面 620 mm）'], ['立柱', '垂直，顶端 30° 斜板'],
             ['功能', '急停承载柱 / 后视与后灯支架'], ['取消', '原推把已去掉，此处不再承受推行载荷']],
        desc: '取消推把后的急停承载柱：两根短立柱立在货台后角，顶端 30° 斜置安装板装蘑菇头按钮，站立与弯腰两种姿势都能单手拍停；柱体同时兼作后视相机与后向灯带的支架，不再承受任何推行力。'
      });
  });
  [['26', '前', 0, .594, 'x'], ['27', '后', 0, -.594, 'x'], ['28', '左', -.364, 0, 'z'], ['29', '右', .364, 0, 'z']].forEach(function (s) {
    const m = box(s[4] === 'x' ? .740 : .010, .011, s[4] === 'x' ? .010 : 1.200, 'led');
    reg(s[0], s[1] + '状态灯带', '载货人机', 'WS2812B 60 灯/m', put(m, s[2], .327, s[3]),
      [s[4] === 'x' ? 0 : (s[2] > 0 ? 1 : -1), 0, s[4] === 'z' ? 0 : (s[3] > 0 ? 1 : -1)], .24, {
        kv: [['灯珠', 'WS2812B 60 灯/m'], ['长度', '≈ 1.1 m'], ['协议', '单线串行，30 fps']],
        desc: '状态灯带：青绿=跟随中，琥珀=避障降速，红色=急停；夜间可视距离 ≥ 50 m。'
      });
  });

  /* 6.3 行走驱动（四角） */
  const corners = [
    ['30', '31', '32', '33', '34', '前左', -1, 1], ['35', '36', '37', '38', '39', '前右', 1, 1],
    ['40', '41', '42', '43', '44', '后左', -1, -1], ['45', '46', '47', '48', '49', '后右', 1, -1]
  ];
  corners.forEach(function (c) {
    const x = c[6] * W.x, z = c[7] * W.z, sx = c[6];
    reg(c[0], c[5] + '轮胎', '行走驱动', '250 mm 充气/实心橡胶',
      put(mkTire(), x, W.r, z, 0, 0, Math.PI / 2), [sx, 0, c[7] * .35], .30, {
        kv: [['规格', 'φ250 × 95 mm'], ['材质', '实心橡胶 / 深纹'], ['载荷', '≤ 120 kg / 轮'], ['滚动阻力', '≤ 0.02']],
        desc: '实心橡胶轮胎，抗扎耐磨；深纹胎面保证在水泥地坪与坡道上的附着。'
      });
    reg(c[1], c[5] + '轮毂', '行走驱动', '铝合金一体轮毂 + 5×M6',
      put(mkHub(), x, W.r, z, 0, 0, Math.PI / 2), [sx, 0, c[7] * .35], .34, {
        kv: [['材质', '6061 一体锻造'], ['规格', '5 × M6 螺栓连接'], ['动平衡', '≤ 8 g·cm']],
        desc: '一体式轮毂，兼作轮毂电机外转子；五颗 M6 螺栓与轮胎法兰连接。'
      });
    reg(c[2], '轮毂电机定子', '行走驱动', '48V 400W 无刷 27 槽',
      put(cyl(.050, W.w - .01, 'dark', 24), x, W.r, z, 0, 0, Math.PI / 2), [sx * 1.15, 0, c[7] * .35], .42, {
        label: c[6] < 0 && c[7] > 0,
        kv: [['功率', '400 W（连续）/ 700 W（峰值）'], ['电压', '48 V'], ['转速', '0–260 rpm'], ['扭矩', '18 N·m @ 轮端']],
        desc: '外转子无刷电机直接驱动轮毂，无减速箱；27 槽 24 极，霍尔 + 编码器双反馈。'
      });
    reg(c[3], c[5] + '电磁刹车盘', '行走驱动', 'φ116 失电制动',
      put(cyl(.058, .012, 'steel', 22), x + sx * .052, W.r, z, 0, 0, Math.PI / 2), [sx, 0, c[7] * .2], .30, {
        kv: [['形式', '失电制动（弹簧抱死）'], ['制动力矩', '12 N·m'], ['释放电压', '24 V']],
        desc: '断电即抱死的电磁刹车，坡道驻车与急停时防止溜车；释放需 24 V 供电。'
      });
    const fen = new THREE.Mesh(new THREE.CylinderGeometry(W.r + .022, W.r + .022, W.w + .03, 20, 1, true, -Math.PI / 2, Math.PI), M('sheet'));
    fen.userData.role = 'sheet';
    fen.material.side = THREE.DoubleSide;
    reg(c[4], c[5] + '挡泥板', '行走驱动', '1.5 mm 冷轧钢板',
      put(edges(fen), x, W.r, z, 0, 0, Math.PI / 2), [sx, .35, c[7] * .3], .28, {
        kv: [['材质', '1.5 mm 冷轧钢板'], ['表面', '喷塑 RAL 7016'], ['固定', '3 × M5 自攻']],
        desc: '半包式挡泥板，阻挡泥水飞溅到电机与线束；内侧贴 3 mm 隔音棉。'
      });
  });

  /* 6.4 动力电源 */
  reg('50', '动力电池包', '动力电源', '48V 20Ah 磷酸铁锂',
    put(mkBattery(), 0, .20, -.10), [0, -.2, -1], .34, {
      label: true,
      kv: [['电芯', '16S 磷酸铁锂 20 Ah'], ['能量', '960 Wh'], ['续航', '≥ 6 h / 18 km'], ['充电', '0→100% 3.5 h'],
           ['防护', 'IP54 + 阻燃外壳'], ['安装', '钢制托盘 + 前侧双锁扣'], ['快换', '拔插式 Anderson 接头，单人 60 s']],
      desc: '磷酸铁锂动力电池组，落在钢制托盘上，前侧两个凸轮锁扣压紧、两侧导向槽定位；主回路用拔插式 Anderson 接头，单人 60 s 可整包抽出换电。'
    });
  reg('51', 'BMS 保护板', '动力电源', '16S 40A 智能均衡',
    put(box(.14, .09, .012, 'pcb'), 0, .20, .056), [0, .1, 1], .30, {
      kv: [['串数', '16S'], ['持续电流', '40 A'], ['保护', '过充/过放/过流/过温'], ['通信', 'CAN / UART'], ['安装', '电池包前端面，灌封 + IP54']],
      desc: '电池管理系统，装在电池包前端面（不在包顶），缩短采样线并避免货台压迫；通过 CAN 向主控上报 SOC、SOH 与单体电压。'
    });
  reg('52', '主接触器', '动力电源', '48V 100A 常开',
    put(cyl(.035, .05, 'plastic', 16), .16, .235, .10), [1, .2, .4], .28, {
      kv: [['额定', '48 V / 100 A'], ['线圈', '24 V 常开'], ['作用', '主回路通断'],
           ['安全链', '急停×3 / 碰撞条×4 / 倾角 > 15° / 绝缘故障 串联断线圈']],
      desc: '主回路接触器，也是安全链的执行末端：三处急停（左右握把 + 前部）、四条碰撞缓冲条、倾角开关、绝缘监测任一断开，线圈失电即切主回路并让电磁刹车失电抱死。'
    });
  reg('53', '保险丝盒', '动力电源', 'MIDI 60A + 4 路 ATO',
    put(box(.09, .05, .06, 'plastic'), -.16, .235, .10), [-1, .2, .4], .28, {
      kv: [['主保险', 'MIDI 60 A'], ['支路', '4 × ATO 10 A'], ['防护', 'IP65 盒体']],
      desc: '主回路与支路熔断保护，便于现场替换；盒盖内侧印有回路图。'
    });
  reg('54', '充电接口', '动力电源', 'XT60 + 2+5 信号针',
    put(box(.05, .035, .02, 'plastic'), .30, .26, .60), [.4, 0, 1], .26, {
      kv: [['主触点', 'XT60'], ['信号', '2 + 5 针'], ['防护', 'IP67 带防尘盖']],
      desc: '充电与调试复合接口，插上充电枪自动切断驱动回路。'
    });
  reg('55', '动力线束', '动力电源', '6 mm² 硅胶线 + 波纹管',
    put(box(.30, .03, .02, 'red'), -.1, .27, .13), [0, .3, 1], .26, {
      kv: [['线径', '6 mm² 硅胶线'], ['耐温', '-40 ~ 200 ℃'], ['护套', '阻燃波纹管 + 扎带固定']],
      desc: '电池到驱动器的主回路线束，双线并行走线，减少电磁干扰。'
    });

  /* 6.5 控制单元 */
  const oBox = new THREE.Group();
  const obBot = box(.34, .005, .16, 'alu'); obBot.position.y = -.0425; oBox.add(obBot);
  const obF = box(.34, .09, .005, 'alu'); obF.position.z = .0775; oBox.add(obF);
  const obB = box(.34, .09, .005, 'alu'); obB.position.z = -.0775; oBox.add(obB);
  const obL = box(.005, .09, .16, 'alu'); obL.position.x = -.1675; oBox.add(obL);
  const obR = box(.005, .09, .16, 'alu'); obR.position.x = .1675; oBox.add(obR);
  reg('56', '控制箱体', '控制单元', '340×160×90 铝压铸 / IP54',
    put(oBox, 0, .238, .34), [0, 1, .3], .95, {
      label: true,
      kv: [['尺寸', '340 × 160 × 90 mm'], ['安装', '吊装在车架舱内、货台正下方'], ['防护', 'IP54'], ['散热', '导热硅胶 + 铝基板 + 鳍片']],
      desc: '电控主箱吊装在车架舱内、货台正下方（图示为开盖状态，实际顶面即货台底板，拆下货台即可维护），货台面保持平整无凸起。'
    });
  reg('57', '主控板', '控制单元', 'STM32H743 + RK3568 双核异构',
    put(box(.22, .008, .11, 'pcb'), 0, .222, .34), [0, 1, .3], .46, {
      label: true,
      kv: [['实时核', 'STM32H743 @ 480 MHz / FreeRTOS'], ['应用核', 'RK3568 四核 A55 / Linux'], ['接口', 'CAN ×2 / UART ×4 / UWB SPI'], ['存储', 'eMMC 32 GB']],
      desc: '双核异构主控：实时核负责电机伺服、安全链与传感器采样；应用核跑编队、语音与网络。'
    });
  reg('58', '左电机驱动器', '控制单元', '48V 30A FOC 双通道',
    put(mkDriver(), -.105, .221, .385), [-.4, .6, .2], .40, {
      kv: [['电压', '24–60 V'], ['电流', '30 A 连续 / 60 A 峰值'], ['控制', 'FOC 三环 + 霍尔/编码器']],
      desc: '左前/左后轮毂电机驱动器，CAN 指令下发，10 kHz 电流环。'
    });
  reg('59', '右电机驱动器', '控制单元', '48V 30A FOC 双通道',
    put(mkDriver(), .105, .221, .385), [.4, .6, .2], .40, {
      kv: [['电压', '24–60 V'], ['电流', '30 A 连续 / 60 A 峰值'], ['控制', 'FOC 三环 + 霍尔/编码器']],
      desc: '右前/右后轮毂电机驱动器，与左驱动器同步采样，实现差速转向。'
    });
  reg('60', '接线端子排', '控制单元', '12 位 5.08 mm 插拔',
    put(box(.13, .022, .03, 'plastic'), 0, .213, .262), [0, .5, -1], .34, {
      kv: [['位数', '12 位'], ['间距', '5.08 mm 插拔式'], ['额定', '300 V / 10 A']],
      desc: '传感器与灯带的汇流端子，编号与线束标签一一对应。'
    });
  reg('61', 'IMU 惯性单元', '控制单元', '6 轴 / 0.02° 分辨率',
    put(box(.035, .012, .03, 'pcb'), .12, .212, .285), [.4, .4, -.4], .30, {
      kv: [['轴数', '6 轴（陀螺 + 加速度）'], ['零偏稳定性', '0.8 °/h'], ['接口', 'SPI 10 MHz']],
      desc: '航迹推算与姿态稳定，与 UWB 距离做 EKF 融合，补偿打滑与坡道。'
    });
  reg('62', '急停按钮', '控制单元', 'φ22 蘑菇头 / 自锁',
    put(mkEstop(), .30, .625, -.578, -.45, 0, 0),
    [1, .2, -.4], .34, {
      label: true,
      kv: [['规格', 'φ22 蘑菇头自锁'], ['触点', '2 NC 强制断开'], ['安装', '右急停立柱顶 30° 斜板'], ['按钮面高', '620 mm']],
      desc: '取消推把后重新布置的右侧急停：蘑菇头斜装在右柱顶端，掌心从上往下拍即可锁定，拍停后旋转释放；斜面朝后上方，站立操作时手的自然落点正对它。'
    });
  reg('63', '蜂鸣器', '控制单元', '85 dB / 2.7 kHz',
    put(cyl(.014, .012, 'plastic', 14), -.20, .212, .285), [-.4, .4, -.4], .26, {
      kv: [['声压', '85 dB @ 10 cm'], ['频率', '2.7 kHz'], ['驱动', 'PWM 方波']],
      desc: '避障、倒车、低电量提示音；夜间自动降 10 dB。'
    });
  reg('64', '4G 天线', '控制单元', '4G/5G 全频段 / 3 dBi 胶棒',
    put(cyl(.008, .17, 'dark', 10), -.30, .655, -.545), [-.6, .8, -.4], .30, {
      kv: [['频段', 'LTE 700–2600 MHz'], ['增益', '3 dBi'], ['接口', 'SMA 公头'], ['安装', '左急停立柱顶，天线顶离地 1.74 m']],
      desc: '远程运维与 OTA 天线，装在左后立柱顶端、远离电池包与金属挡板；GNSS 另设独立天线置于前左角柱顶帽内。'
    });
  reg('65', '状态显示屏', '控制单元', '2.4" 320×240 / 阳光下可读',
    put(box(.075, .052, .008, 'glass'), 0, .246, .2565), [0, .5, -1], .34, {
      kv: [['尺寸', '2.4 英寸'], ['分辨率', '320 × 240'], ['亮度', '800 cd/m²']],
      desc: '就地显示跟随状态、电量与故障码，无需掏手机即可排查。'
    });

  /* 6.6 感知定位 */
  /* 6.6 前脸传感面板：把原桅杆/横梁上的传感器全部收进车身 */
  reg('117', '前脸传感面板', '感知定位', 'PC/ABS 740×90×90 / IP65',
    put(mkPanel(), 0, .369, .565), [0, 1, .25], .85, {
      label: true,
      kv: [['壳体', 'PC/ABS 注塑'], ['尺寸', '740 × 90 × 90 mm'],
           ['防护', 'IP65 · 硅胶胶圈'], ['窗口', '烟色 PC 整条'],
           ['安装', '货台前梁 4×M5'], ['维护', '手拧螺钉快拆 30 s']],
      desc: '把原先装在桅杆横梁上的雷达、深度相机、双 UWB、补光灯、车际通信天线全部收进这块前脸面板：外壳注塑、整条烟色视窗透光透波，正面看不到任何外露传感器。整车最高点由 822 mm 降到围栏上沿 488 mm，过门洞、上厢式货车都不再刮碰。'
    });
  reg('118', '光学视窗', '感知定位', '烟色 PC 3 mm / AR 镀膜',
    put(box(.70, .050, .005, 'glass'), 0, .372, .6105), [0, .3, 1], 1.6, {
      kv: [['材质', 'PC 3 mm 烟色'], ['镀膜', '双面 AR'],
           ['透过率', '≥ 88 % @ 905 nm'], ['透波', '5.9/6.5 GHz < 0.5 dB'], ['表面', '疏水涂层']],
      desc: '一整条烟色视窗：激光雷达、深度相机、补光灯、UWB 与车际通信天线都从它后面工作，外部只需擦这一条面，不会像外置传感器那样被泥水糊住镜头或撞歪。'
    });
  reg('68', '2D 激光雷达', '感知定位', '360° / 12 m / 10 Hz',
    put(mkLidar(), -.16, .372, .556),
    [-.2, .25, 1], 2.6, {
      label: true,
      kv: [['扫描', '360° 机芯 / 前向 220° 出窗'], ['测距', '±2 cm'], ['接口', 'Ethernet'], ['光心高度', '372 mm'], ['作用', 'SLAM 与低矮障碍']],
      desc: '雷达整机藏在前脸面板里，只把 220° 前向扇区从视窗射出：背面本来就是车体，后向由后视相机、四只超声与碰撞条覆盖，所以不需要 360° 出窗。扫描面降到 372 mm，更容易扫到托盘边、地锁这类低矮物。'
    });
  reg('69', '深度相机', '感知定位', 'RGB-D 640×480 / 0.3–3 m',
    put(mkCam(), .06, .372, .556), [.15, .2, 1], 2.3, {
      label: true,
      kv: [['分辨率', '640 × 480 @ 30 fps'], ['深度范围', '0.3 – 3 m'], ['视场角', 'H 87° / V 58°'], ['俯角', '12°（覆盖 1.5–7 m 人体）']],
      desc: '深度相机识别人体轮廓与腿部姿态，实现无标签跟随与手势交互；装在前脸面板内、与雷达同一水平面，下压 12° 让 1.5–7 m 的腿部落进视场中心。'
    });
  [[-1, '70', '左'], [1, '71', '右']].forEach(function (s) {
    reg(s[1], s[2] + 'UWB 基站', '感知定位', 'DW3000 / PDoA 测角',
      put(mkUwb(), s[0] * .27, .372, .556), [s[0] * .55, .2, 1], 2.5, {
        label: s[0] < 0,
        kv: [['芯片', 'DW3000（IEEE 802.15.4z）'], ['测距', '±5 cm'], ['测角', 'PDoA ±5°'], ['刷新', '50 Hz'], ['基线', '540 mm']],
        desc: '双基站 PDoA 测角：两站 540 mm 基线相位差解算方位，与距离一起送入 EKF；两站分置前脸面板两端、同一水平面，基线不随货物高度变化。'
      });
  });
  [['72', '前左超声波', -.22, .12, .63], ['73', '前中超声波', 0, .12, .635], ['74', '前右超声波', .22, .12, .63],
   ['75', '后左超声波', -.22, .12, -.635], ['76', '后右超声波', .22, .12, -.635],
   ['77', '左侧超声波', -.395, .12, .2], ['78', '右侧超声波', .395, .12, .2]
  ].forEach(function (u) {
    const left = u[2] < 0, front = u[4] > 0;
    reg(u[0], u[1], '感知定位', '40 kHz / 0.2–3 m',
      put(cyl(.014, .016, 'plastic', 14), u[2], u[3], u[4],
        front || u[4] < 0 ? Math.PI / 2 : 0, 0, left ? Math.PI / 2 : (u[4] > 0 || u[4] < 0) ? 0 : Math.PI / 2),
      [u[2] > 0 ? .5 : -.5, 0, front ? .6 : -.5], .22, {
        kv: [['频率', '40 kHz'], ['量程', '0.2 – 3 m'], ['波束', '60°']],
        desc: '近距补盲超声波，覆盖玻璃、镜面等激光雷达易漏检的障碍。'
      });
  });
  reg('79', '碰撞缓冲条', '感知定位', 'EPDM 发泡 + 双触点',
    put(box(.76, .03, .02, 'rubber'), 0, .17, .625), [0, 0, 1], .26, {
      kv: [['材质', 'EPDM 发泡'], ['触发', '双触点冗余'], ['响应', '≤ 20 ms 停车']],
      desc: '前部碰撞缓冲条，受压即触发安全链停车，保护人员与货物。'
    });
  [[-1, '80', '左'], [1, '81', '右']].forEach(function (s) {
    reg(s[1], s[2] + '补光灯', '感知定位', '3 W / 6500 K / 120°',
      put(join(box(.042, .024, .014, 'dark'), put(box(.036, .018, .004, 'lamp'), 0, 0, .009)),
        .06 + s[0] * .10, .372, .556), [s[0] * .35, .2, 1], 2.1, {
        kv: [['功率', '3 W'], ['色温', '6500 K'], ['角度', '120°'], ['安装', '前脸视窗内，夹在相机两侧'], ['联动', '环境光 < 30 lux 自动开']],
        desc: '夜间补光灯藏在视窗内、夹着深度相机两侧出光：光轴与相机同高，光斑落在 1.5–7 m 跟随区，也不会像外置灯那样在雨夜被泥水糊住。'
      });
  });
  reg('82', '倾角传感器', '感知定位', '双轴 ±90° / 0.1°',
    put(box(.03, .01, .022, 'pcb'), 0, .226, .30), [-.3, .4, -.4], .26, {
      kv: [['量程', '双轴 ±90°'], ['精度', '0.1°'], ['报警', '> 8° 降速，> 15° 停车'], ['安装', '控制箱内（近质心）']],
      desc: '坡度与倾覆监测：超过阈值自动降速或停车，防止侧翻与溜车；随主控板一起装在控制箱内、靠近整车质心，减少车体振动引入的假倾角。'
    });
  reg('83', '人员随行标签', '感知定位', 'UWB + BLE 5.0 双模 / 卡片式',
    put(box(.065, .012, .09, 'plastic'), .245, .331, -.40), [.5, .6, -.2], .30, {
      label: true,
      kv: [['尺寸', '65 × 90 × 12 mm（卡片）'], ['通信', 'UWB 6.5 GHz + BLE 5.0'], ['续航', '≥ 40 h'], ['佩戴', '挂绳 / 磁吸夹']],
      desc: '随行标签与车体双基站完成测距测角；BLE 通道用于身份识别与就近配对。（示意：可拆卸配件）'
    });
  /* 6.7 承载、快换与安全件（第二轮工程校核补充） */
  /* 称重传感器：四角垫装，夹在底板与货台之间 */
  [['90', '前左', -1, 1], ['91', '前右', 1, 1], ['92', '后左', -1, -1], ['93', '后右', 1, -1]].forEach(function (c) {
    const m = join(cyl(.020, .008, 'alu2', 18), put(box(.044, .004, .044, 'steel'), 0, .006, 0));
    reg(c[0], '称重传感器 ' + c[1], '车架结构', '单点 100 kg / C3',
      put(m, c[2] * .30, .302, c[3] * .50), [0, 1, 0], .18, {
        label: c[0] === '90',
        kv: [['量程', '100 kg 单点'], ['精度', 'C3 / 0.02% FS'], ['输出', '2 mV/V'], ['数量', '4 只，四角垫装']],
        desc: '四角垫装式称重传感器，货台四角分别压在其上；空车自动去皮，偏载 > 15% 时提示货物重心偏移。'
      });
  });
  /* 减震垫：轮架与纵梁之间 */
  [['94', '前左', -1, 1], ['95', '前右', 1, 1], ['96', '后左', -1, -1], ['97', '后右', 1, -1]].forEach(function (c) {
    reg(c[0], '减震垫 ' + c[1], '车架结构', '丁腈橡胶 55×62×25',
      put(box(.055, .025, .062, 'rubber'), c[2] * .315, .2575, c[3] * .44), [0, 1, 0], .16, {
        kv: [['材质', 'NBR 70 Shore A'], ['尺寸', '55 × 62 × 25 mm'], ['数量', '每轮上下 2 块'], ['隔振', '10–50 Hz 传递率 ≤ 0.6']],
        desc: '轮架与纵梁之间的橡胶减震垫，吸收地砖、路缘的高频冲击，降低轮毂电机轴承与前脸雷达的振动载荷。'
      });
  });
  /* 电池快换：托盘 + 双锁扣 */
  reg('98', '电池托盘', '动力电源', '2.0 mm 冷轧钢板折弯',
    put(join(
      box(.44, .010, .36, 'steel'),
      put(box(.44, .040, .012, 'steel'), 0, .020, .174),
      put(box(.44, .040, .012, 'steel'), 0, .020, -.174),
      put(box(.012, .040, .34, 'steel'), -.214, .020, 0),
      put(box(.012, .040, .34, 'steel'), .214, .020, 0),
      put(box(.012, .008, .30, 'alu2'), -.222, .030, 0),
      put(box(.012, .008, .30, 'alu2'), .222, .030, 0),
      put(box(.40, .004, .34, 'seal'), 0, .008, 0)
    ), 0, .105, -.10), [0, -1, 0], .26, {
      label: true,
      kv: [['材质', 'SPCC 2.0 mm'], ['尺寸', '440 × 360 × 12 mm'], ['结构', '四边折边 + 两侧导向条 + 减震垫']],
      desc: '电池托盘固定在两根纵梁之间，两侧导向槽保证换电时整包直进直出；托盘下留 45 mm 走线空间。'
    });
  const latch = join(
    box(.030, .034, .018, 'alu2'), put(cyl(.006, .05, 'steel', 10), 0, .028, 0, 0, 0, Math.PI / 2)
  );
  reg('99', '电池锁扣', '动力电源', '凸轮压紧 / 双点',
    put(latch, .13, .20, .052), [0, .2, 1], .24, {
      kv: [['形式', '凸轮压紧'], ['数量', '2 个（左右各一）'], ['防脱', '自锁 + 二次保险']],
      desc: '前侧两个凸轮锁扣把电池包压紧在托盘上，扳手一扣即锁；松开后可整包抽出，60 s 完成换电。'
    });
  /* 电控箱散热 */
  const hs = new THREE.Group();
  for (let i = 0; i < 9; i++) hs.add(put(box(.006, .058, .026, 'alu2'), -.152 + i * .038, 0, 0));
  reg('100', '驱动器散热片', '控制单元', '9 片铝鳍 / 导热硅胶',
    put(hs, 0, .238, .424), [0, 0, 1], .26, {
      label: true,
      kv: [['形式', '9 片铝鳍'], ['基板', '3 mm 6063'], ['界面', '2 W/m·K 导热硅胶垫'], ['散热', '≈ 12 W @ ΔT 25 K']],
      desc: '压铸箱后壁外侧的铝鳍片，把双驱动器的开关损耗导出箱外；鳍片朝后，避开货台与人员。'
    });
  reg('101', '散热风扇', '控制单元', '40×40×10 / IP55',
    put(join(cyl(.026, .012, 'dark', 20), cyl(.010, .016, 'plastic', 14)), .176, .238, .34, 0, 0, Math.PI / 2), [1, 0, 0], .24, {
      kv: [['尺寸', '40 × 40 × 10 mm'], ['风量', '8 CFM'], ['控制', '> 55 ℃ 启停'], ['防护', 'IP55 防尘网']],
      desc: '箱侧强制风冷风扇，温度超过 55 ℃ 才启动；与后壁鳍片形成前后贯通风道。'
    });
  /* 侧后防撞触边 */
  [[-1, '102', '左'], [1, '103', '右']].forEach(function (s) {
    reg(s[1], s[2] + '侧防撞条', '感知定位', 'EPDM 发泡 / 双触点',
      put(box(.018, .028, .50, 'rubber'), s[0] * .402, .17, 0), [s[0], 0, 0], .22, {
        kv: [['材质', 'EPDM 发泡 + 铝芯'], ['长度', '500 mm'], ['触发', '双触点冗余'], ['响应', '≤ 20 ms 停车']],
        desc: '侧向碰撞缓冲条，覆盖前后轮之间的车身侧面；人员或车辆从侧向接近时先于结构接触即触发停车。'
      });
  });
  reg('104', '后防撞条', '感知定位', 'EPDM 发泡 / 双触点',
    put(box(.75, .03, .02, 'rubber'), 0, .17, -.644), [0, 0, -1], .22, {
      kv: [['材质', 'EPDM 发泡'], ['长度', '750 mm'], ['触发', '双触点冗余'], ['倒车', '触发即停']],
      desc: '尾部缓冲条，覆盖倒车与后向跟随工况；与后向超声形成「软触 + 超声」双重冗余。'
    });
  reg('105', '后中超声波', '感知定位', '40 kHz / 0.2–3 m',
    put(cyl(.014, .016, 'plastic', 14), 0, .12, -.638, Math.PI / 2, 0, 0), [0, 0, -1], .22, {
      kv: [['频率', '40 kHz'], ['量程', '0.2 – 3 m'], ['波束', '60°'], ['布置', '后向 3 只（左/中/右）']],
      desc: '补齐后向正中的超声测距，与左右两只共同覆盖 180° 尾部盲区，使超声波总数与后向 3 只的布置图一致。'
    });
  /* 三处急停 */
  [['106', '后左急停', -.30, .625, -.578, -1, .2, -.4, 0],
   ['107', '前部急停', -.373, .369, .565, -1, .25, .35, -Math.PI / 2]].forEach(function (s) {
    const g = mkEstop();
    reg(s[0], s[1], '控制单元', 'φ22 蘑菇头 / 自锁',
      put(g, s[2], s[3], s[4], s[0] === '106' ? -.45 : 0, s[7], 0), [s[5], s[6], s[7] ? 1 : -.4], .34, {
        kv: [['规格', 'φ22 蘑菇头自锁'], ['触点', '2 NC 强制断开'], ['位置', '后左柱顶 / 前脸面板左端（共 3 处）'], ['连线', '串联进安全链']],
        desc: '另外两处急停：后左柱顶与前脸左下各一，加上后右柱顶那只共三处，任意位置单手可拍停；三个常闭触点串联，任一处断开即切主回路并抱闸。'
      });
  });
  /* 定位与车际通信 */
  reg('108', 'GNSS 天线', '感知定位', '双频 RTK / 角柱顶帽',
    put(join(cyl(.020, .014, 'dark', 20), put(cyl(.045, .003, 'alu2', 24), 0, -.007, 0)), -.30, .500, .50), [0, .4, 1], 1.9, {
      label: true,
      kv: [['频段', 'L1/L2 双频'], ['定位', 'RTK 固定解 ±2 cm'], ['高度', '顶帽内 500 mm'], ['地平面', 'φ90 金属接地板']],
      desc: '取消桅杆后，GNSS 挪到前左角柱顶的 20 mm 塑料顶帽里，上面压 φ90 金属接地板抑制多路径；上方无金属遮挡，城市峡谷里固定率下降时自动切惯导推算。'
    });
  reg('109', '车际通信模组', '控制单元', '50×30×20 mm / 内置屏蔽腔',
    put(join(box(.05, .020, .030, 'pcb'),
      put(box(.052, .004, .032, 'alu'), 0, .012, 0)),
      -.10, .258, .305), [-.8, .25, -.6], .46, {
      label: true,
      kv: [['方案', 'UWB 车队测距（主）/ V2X 802.11p（预留）'], ['安装', '控制箱内屏蔽腔（内置）'],
           ['天线', '板载 PCB ×2，装前脸视窗内'], ['作用', '多车串联、车间距保持'], ['接口', 'CAN + UART']],
      desc: '内置式车际通信模组：板卡与控制箱内的主控同舱，外层加铝屏蔽罩防干扰，射频经同轴馈线引到前脸视窗内侧的板载天线——整车外部再也看不到模组与天线，装卸货不会撞到。'
    });
  reg('116', '车际通信天线', '感知定位', 'UWB 6.5 / V2X 5.9 GHz 板载 ×2',
    put(join(put(box(.05, .004, .03, 'pcb'), -.20, 0, 0), put(box(.05, .004, .03, 'pcb'), .20, 0, 0)),
      .05, .352, .556), [.2, .25, 1], 2.4, {
      label: true,
      kv: [['频段', 'UWB 6.5 GHz / V2X 5.9 GHz'], ['形式', '板载 PCB ×2，间距 400 mm'], ['增益', '板载 3 dBi'], ['安装', '前脸视窗内侧（不外露）']],
      desc: '车际通信天线也做成板载：两片 PCB 天线贴在前脸视窗内侧左右两端，间距 400 mm 做空间分集；外壳是透波 PC，整车外部再没有一根天线杆，过门洞时不会刮断。'
    });
  /* 线束：低压信号 + UWB 馈线 */
  const lv = join(
    put(box(.014, .014, .92, 'dark'), -.255, .272, -.06),
    put(box(.22, .014, .014, 'dark'), -.15, .272, .40)
  );
  reg('110', '低压线束', '动力电源', 'CAN 2.0B + 传感器 24V',
    put(lv, 0, 0, 0), [0, .3, -1], .26, {
      kv: [['回路', 'CAN ×2 / 24 V 传感 / 12 V 灯带'], ['线径', '0.5 / 1.0 mm²'], ['护套', '阻燃波纹管 + 每 150 mm 扎带'], ['接插件', 'M12 A 编码 IP67']],
      desc: '控制箱到四轮的 CAN 与传感器线束，沿左纵梁内侧走线，用波纹管与扎带固定；末端为 M12 防水接插件，便于单轮更换。'
    });
  reg('111', 'UWB 馈线', '感知定位', 'RG178 低损耗同轴',
    put(join(put(cyl(.0032, .10, 'dark', 8), -.24, .355, .52), put(cyl(.0032, .22, 'dark', 8), -.24, .305, .41, Math.PI / 2, 0, 0)),
      0, 0, 0), [.3, -.6, -.6], .24, {
      kv: [['线型', 'RG178 低损耗同轴'], ['插损', '≤ 0.6 dB/m @ 6.5 GHz'], ['长度', '≈ 0.45 m'], ['接头', 'SMA 直角']],
      desc: '双 UWB 基站到主控的射频馈线，从前脸面板背面下沿走线槽、穿进控制箱；两站等长走线，保证 PDoA 相位一致性。'
    });
  /* 前挡杆（可翻倒） */
  reg('112', '前挡杆', '载货人机', 'φ28 × 1.5 / 660 mm 可翻倒',
    put(join(cyl(.014, .66, 'steel', 14), put(cyl(.014, .66, 'steel', 14), 0, -.046, 0)), 0, .488, .52, 0, 0, Math.PI / 2),
    [0, .5, 1], .30, {
      label: true,
      kv: [['材质', 'Q235 φ28×1.5'], ['长度', '660 mm'], ['形式', '上/中双杆，铰接可翻倒'], ['锁扣', '右侧单点搭扣']],
      desc: '前挡杆做成可翻倒的活动栏：左侧两点铰接、右侧一个搭扣，取放货物时整片向前翻下 95°，不再需要拆立柱。'
    });
  reg('113', '前挡杆铰链', '载货人机', '不锈钢合页 ×2',
    put(join(box(.018, .030, .026, 'steel'), put(cyl(.004, .036, 'alu2', 10), 0, 0, 0, Math.PI / 2, 0, 0)),
      -.315, .488, .52), [-1, 0, 0], .22, {
      kv: [['形式', '销轴合页'], ['数量', '2 个（上/中杆各一）'], ['材质', '304 不锈钢'], ['翻倒角', '95°']],
      desc: '前挡杆左侧的两个销轴合页，翻倒时绕 z 向轴旋转；销轴可抽出，便于整片拆下。'
    });
  reg('114', '前挡杆锁扣', '载货人机', '弹簧搭扣 / 单点',
    put(join(box(.022, .026, .016, 'alu2'), put(cyl(.005, .022, 'steel', 8), 0, .02, 0)), .318, .488, .52),
    [1, .2, 0], .20, {
      kv: [['形式', '弹簧搭扣'], ['位置', '右侧立柱'], ['保持力', '≥ 120 N'], ['操作', '单指按压开启']],
      desc: '前挡杆右侧的弹簧搭扣，单指按下即可解锁翻倒；行车时靠弹簧预紧防止颠簸自行打开。'
    });
  reg('115', '后视相机', '感知定位', '120° / 0.3–6 m / 30 fps',
    put(join(box(.052, .034, .026, 'dark'), put(cyl(.016, .008, 'glass', 20), 0, 0, -.018, Math.PI / 2, 0, 0)),
      0, .47, -.60), [0, .3, -1], .26, {
      kv: [['视场', '120° 广角'], ['量程', '0.3 – 6 m'], ['帧率', '30 fps'], ['安装', '后围栏上杆中部，朝后下方 15°']],
      desc: '取消推把后加装的后视相机：倒车、窄道会车与后方随行人员都在视野内，画面经 4G 回传 APP，也用于后向避障的冗余确认。'
    });
  /* 紧固件 */
  [['84', -1, 1], ['85', 1, 1], ['86', -1, -1], ['87', 1, -1]].forEach(function (b, i) {
    reg(b[0], 'M8×25 内六角螺栓 ' + (i + 1), '紧固件', '304 不锈钢 / 8.8 级',
      put(cyl(.008, .025, 'steel', 6), b[1] * postX, DECK_Y - .012, b[2] * postZ), [b[1] * .5, -.6, b[2] * .5], .30, {
        kv: [['规格', 'M8 × 25'], ['材质', '304 不锈钢'], ['扭矩', '24 N·m'], ['数量', '4 颗']],
        desc: '立柱与底板的连接螺栓，配尼龙嵌件防松螺母。'
      });
  });
  [[-1, 1, '88'], [1, 1, '89']].forEach(function (s, i) {
    reg(s[2], 'M5×16 沉头螺钉 ' + (i + 1), '紧固件', '304 不锈钢',
      put(cyl(.004, .016, 'steel', 6), s[0] * .12, .40, .245), [s[0] * .4, .5, -.6], .26, {
        kv: [['规格', 'M5 × 16 沉头'], ['材质', '304'], ['扭矩', '5 N·m']],
        desc: '控制箱顶盖固定螺钉，盖板下压导热硅胶垫贴合功率器件。'
      });
  });

  /* ======================= 6z. 实物照片贴面（参考图） ======================= */
  // 把用户提供的部件实物参考图贴到对应零件的朝向面上，正面看即「实物」
  const PHOTO_MAP = {
    "10": "载货平板",
    "50": "动力电池包",
    "51": "BMS保护板",
    "52": "主接触器",
    "53": "保险丝盒",
    "54": "充电接口",
    "55": "动力线束",
    "56": "控制箱体",
    "59": "左右电机驱动器",
    "60": "接线端子排",
    "61": "IMU惯性单元",
    "62": "急停按钮",
    "63": "蜂鸣器",
    "65": "状态显示屏",
    "68": "2D激光雷达",
    "69": "深度相机",
    "79": "碰撞缓冲条",
    "82": "倾角传感器",
    "83": "人员随行标签",
    "108": "4GGNSS天线"
  };
  (function photoFaces() {
    if (!window.PHOTOS) return;
    const loader = new THREE.TextureLoader();
    const cache = {};
    function opaqueBg(img) {
      try {
        const c = document.createElement('canvas'); c.width = c.height = 40;
        const g = c.getContext('2d'); g.drawImage(img, 0, 0, 40, 40);
        const d = g.getImageData(0, 0, 40, 40).data;
        let op = 0;
        for (let k = 0; k < 40 * 40; k++) if (d[k * 4 + 3] > 245) op++;
        return op / (40 * 40) > .965;   // 四角与整体都不透明 => 背景没抠干净
      } catch (e) { return false; }
    }
    parts.forEach(function (p) {
      if (p.obj.userData.realMesh) return;   // 真实 CAD 网格不再叠加平面照片贴面
      const key = PHOTO_MAP[p.id];
      if (!key || !window.PHOTOS[key]) return;
      p.obj.updateMatrixWorld(true);
      const inv = new THREE.Matrix4().copy(p.obj.matrixWorld).invert();
      const box = new THREE.Box3(); const tmpM = new THREE.Matrix4();
      p.obj.traverse(function (o) {
        if (!o.isMesh) return;
        if (!o.geometry.boundingBox) o.geometry.computeBoundingBox();
        tmpM.multiplyMatrices(inv, o.matrixWorld);
        box.union(o.geometry.boundingBox.clone().applyMatrix4(tmpM));
      });
      if (box.isEmpty()) return;
      const sz = box.getSize(new THREE.Vector3());
      const ctr = box.getCenter(new THREE.Vector3());
      if (sz.x < .012 || sz.y < .012) return;
      const flatTop = sz.y < Math.min(sz.x, sz.z) * .45;
      const fw = sz.x, fh = flatTop ? sz.z : sz.y;
      let tex = cache[key];
      if (!tex) { tex = loader.load(window.PHOTOS[key]); tex.encoding = THREE.sRGBEncoding; tex.anisotropy = 8; cache[key] = tex; }
      const build = function () {
        if (!tex.image || opaqueBg(tex.image)) return;
        const ar = tex.image.width / tex.image.height;
        let w = fw * .97, h = fh * .97;
        if (w / h > ar) w = h * ar; else h = w / ar;
        const mat = new THREE.MeshStandardMaterial({
          map: tex, transparent: true, alphaTest: .35, roughness: .58, metalness: .06,
          envMapIntensity: .30, polygonOffset: true, polygonOffsetFactor: -4, polygonOffsetUnits: -4
        });
        const pl = new THREE.Mesh(new THREE.PlaneGeometry(w, h), mat);
        pl.userData.pid = p.id; pl.userData.decal = true; pl.castShadow = false;
        if (flatTop) { pl.rotation.x = -Math.PI / 2; pl.position.set(ctr.x, box.max.y + .0016, ctr.z); }
        else pl.position.set(ctr.x, ctr.y, box.max.z + .0016);
        p.obj.add(pl);
      };
      if (tex.image) build(); else tex.onLoad = build;
    });
  })();

  /* ============================ 7. 标签 ============================ */
  const labelLayer = $('labels');
  const labels = [];
  /* 收在前脸面板里的件：不拆解时不挂标签，避免标签指向外壳内部；一拆就出来 */
  const INNER = { '68': 1, '69': 1, '70': 1, '71': 1, '80': 1, '81': 1, '108': 1, '116': 1, '118': 1 };
  parts.forEach(function (p) { if (INNER[p.id]) p.inner = true; });
  parts.forEach(function (p) {
    if (!p.label) return;
    const el = document.createElement('div');
    el.className = 'lb';
    el.innerHTML = '<div class="box"><div class="n">' + p.name + '</div><div class="s">' + p.spec + '</div></div><div class="stem"></div><div class="pt"></div>';
    $('labels').appendChild(el);
    labels.push({ p: p, el: el });
  });
  const v3 = new THREE.Vector3();
  function updateLabels() {
    updateDims();
    if (!state.labels) { labels.forEach(function (l) { l.el.classList.remove('in'); }); return; }
    const w = innerWidth, h = innerHeight;
    const padL = w > 1180 ? 306 : 16, padR = w > 820 ? 336 : 246;
    const list = [];
    labels.forEach(function (l) {
      if (l.p.inner && state.E < .22) { l.el.classList.remove('in'); return; }
      l.p.obj.getWorldPosition(v3);
      v3.y += .06;
      v3.project(camera);
      const x = (v3.x * .5 + .5) * w, y = (-v3.y * .5 + .5) * h;
      if (v3.z < 1 && x > padL && x < w - padR && y > 84 && y < h - 70) list.push({ l: l, x: x, y: y });
    });
    list.sort(function (a, b) { return a.y - b.y; });
    const placed = [];
    list.forEach(function (it) {
      const b = it.l.el.firstChild;
      const bw = b.offsetWidth || 120, bh = b.offsetHeight || 32;
      let yy = it.y, ok = false;
      for (let k = 0; k < 48; k++) {
        const r = { x1: it.x - bw / 2, x2: it.x + bw / 2, y1: yy - bh - 16, y2: yy - 15 };
        const hit = placed.some(function (p) {
          return !(r.x2 < p.x1 - 6 || r.x1 > p.x2 + 6 || r.y2 < p.y1 - 6 || r.y1 > p.y2 + 6);
        });
        if (!hit) { ok = true; break; }
        yy -= (bh * .5 + 9);
      }
      if (!ok && yy < 90) { it.l.el.classList.remove('in'); return; }
      const r = { x1: it.x - bw / 2, x2: it.x + bw / 2, y1: yy - bh - 16, y2: yy - 15 };
      placed.push(r);
      it.l.el.style.transform = 'translate(-50%,-100%) translate(' + it.x.toFixed(1) + 'px,' + yy.toFixed(1) + 'px)';
      it.l.el.style.setProperty('--st', Math.max(8, Math.round(yy - it.y - 8)) + 'px');
      it.l.el.classList.add('in');
    });
  }

  /* ============================ 7b. 尺寸标注 ============================ */
  const dimGroup = new THREE.Group(); dimGroup.visible = false; scene.add(dimGroup);
  const dimMat = new THREE.LineBasicMaterial({ color: 0x2ee6d0, transparent: true, opacity: .78, depthTest: false });
  const dimTags = [];
  function addDim(p1, p2, text, tick) {
    const A = new THREE.Vector3(p1[0], p1[1], p1[2]), B = new THREE.Vector3(p2[0], p2[1], p2[2]);
    dimGroup.add(new THREE.Line(new THREE.BufferGeometry().setFromPoints([A, B]), dimMat));
    const t = new THREE.Vector3(tick[0], tick[1], tick[2]).multiplyScalar(.05);
    [A, B].forEach(function (pt) {
      dimGroup.add(new THREE.Line(new THREE.BufferGeometry().setFromPoints([
        pt.clone().add(t), pt.clone().sub(t)]), dimMat));
    });
    const el = document.createElement('div');
    el.className = 'dim'; el.textContent = text;
    $('labels').appendChild(el);
    dimTags.push({ pos: A.clone().add(B).multiplyScalar(.5), el: el });
  }
  addDim([.47, .006, .63], [.47, .006, -.63], '车长 1260', [1, 0, 0]);
  addDim([-.39, .006, -.72], [.39, .006, -.72], '车宽 780', [0, 0, 1]);
  addDim([-.505, .006, .60], [-.505, .324, .60], '台面 324', [1, 0, 0]);
  addDim([.505, .006, -.54], [.505, .488, -.54], '整车高 488', [1, 0, 0]);
  addDim([0, .006, -.44], [0, .006, .44], '轴距 880', [1, 0, 0]);
  addDim([-.355, .006, .29], [.355, .006, .29], '轮距 710', [0, 0, 1]);
  function updateDims() {
    const w = innerWidth, h = innerHeight;
    dimTags.forEach(function (d) {
      v3.copy(d.pos).project(camera);
      const x = (v3.x * .5 + .5) * w, y = (-v3.y * .5 + .5) * h;
      const on = state.dim && v3.z < 1 && x > 4 && x < w - 4 && y > 4 && y < h - 4;
      d.el.style.transform = 'translate(-50%,-50%) translate(' + x.toFixed(1) + 'px,' + y.toFixed(1) + 'px)';
      if (on !== d.on) { d.el.classList.toggle('in', on); d.on = on; }
    });
  }

  /* ============================ 8. 部件清单 ============================ */
  const CATS = ['车架结构', '载货人机', '行走驱动', '动力电源', '控制单元', '感知定位', '紧固件'];
  function buildList() {
    const box = $('plist'); box.innerHTML = '';
    CATS.forEach(function (c) {
      const list = parts.filter(function (p) { return p.cat === c; });
      if (!list.length) return;
      const head = document.createElement('button');
      head.className = 'cat';
      head.innerHTML = c + '<em>' + list.length + '</em><i>▾</i>';
      const grp = document.createElement('div');
      grp.className = 'grp open';
      head.onclick = function () {
        grp.classList.toggle('open');
        head.querySelector('i').textContent = grp.classList.contains('open') ? '▾' : '▸';
      };
      list.forEach(function (p) {
        const row = document.createElement('div');
        row.className = 'prow'; row.dataset.id = p.id;
        row.innerHTML = '<span class="dot"></span><span class="nm">' + p.name + '</span><span class="sp">' + p.spec + '</span>';
        row.onclick = function () { select(p); focusPart(p); };
        row.onmouseenter = function () { row.classList.add('hov'); };
        row.onmouseleave = function () { row.classList.remove('hov'); };
        grp.appendChild(row);
      });
      box.appendChild(head); box.appendChild(grp);
    });
    $('plistN').textContent = parts.length;
    $('sParts').textContent = parts.length;
    $('tagParts').textContent = parts.length + ' 个可拆部件';
  }
  $('q').oninput = function () {
    const v = this.value.trim().toLowerCase();
    document.querySelectorAll('#plist .prow').forEach(function (r) {
      const ok = !v || r.textContent.toLowerCase().indexOf(v) >= 0;
      r.style.display = ok ? '' : 'none';
    });
    document.querySelectorAll('#plist .grp').forEach(function (g) {
      let any = false;
      g.querySelectorAll('.prow').forEach(function (r) { if (r.style.display !== 'none') any = true; });
      g.style.display = any ? '' : 'none';
      if (any) g.classList.add('open');
    });
  };

  /* ============================ 9. 选中与详情 ============================ */
  let glow = null;
  function select(p) {
    if (state.sel && state.sel.mat0) {
      state.sel.obj.traverse(function (o) {
        if (o.isMesh && o.userData.role && o.material !== state.sel.mat0) { o.material = M(o.userData.role); }
      });
      if (state.sel.glow) { scene.remove(state.sel.glow); state.sel.glow = null; }
    }
    state.sel = null;
    document.querySelectorAll('#plist .prow.sel').forEach(function (r) { r.classList.remove('sel'); });
    if (!p) { $('detail').classList.remove('show'); $('sSel').textContent = '—'; return; }
    p.obj.traverse(function (o) {
      if (!o.isMesh || !o.userData.role) return;
      const base = M(o.userData.role);
      const m = base.clone();
      m.emissive = new THREE.Color(0x2ee6d0);
      m.emissiveIntensity = .30;
      m.color.lerp(new THREE.Color(0xffffff), .10);
      o.material = m;
    });
    p.mat0 = M('sheet');
    // 光晕
    const bb = new THREE.Box3().setFromObject(p.obj);
    const c = bb.getCenter(new THREE.Vector3());
    const sz = bb.getSize(new THREE.Vector3());
    const g2 = new THREE.Sprite(new THREE.SpriteMaterial({
      map: glowTex(), color: 0x2ee6d0, transparent: true, opacity: .55,
      blending: THREE.AdditiveBlending, depthWrite: false
    }));
    const r2 = Math.max(.16, Math.max(sz.x, sz.y, sz.z) * .75);
    g2.scale.set(r2, r2, 1); g2.position.copy(c); g2.userData.base = r2;
    scene.add(g2);
    p.glow = g2;
    state.sel = p;
    // 面板
    $('dName').textContent = p.name;
    $('dCat').textContent = p.cat;
    $('dId').textContent = 'P-' + String(p.id).padStart(2, '0');
    $('dKv').innerHTML = p.kv.map(function (k) { return '<div class="k"><b>' + k[0] + '</b><span>' + k[1] + '</span></div>'; }).join('');
    $('dDsc').textContent = p.desc;
    $('detail').classList.add('show');
    $('sSel').textContent = p.name;
    const row = document.querySelector('#plist .prow[data-id="' + p.id + '"]');
    if (row) { row.classList.add('sel'); row.scrollIntoView({ block: 'nearest' }); }
  }
  let _glow = null;
  function glowTex() {
    if (_glow) return _glow;
    const c = document.createElement('canvas'); c.width = c.height = 128;
    const g = c.getContext('2d');
    const rg = g.createRadialGradient(64, 64, 4, 64, 64, 64);
    rg.addColorStop(0, 'rgba(255,255,255,.95)');
    rg.addColorStop(.35, 'rgba(120,255,235,.45)');
    rg.addColorStop(1, 'rgba(46,230,208,0)');
    g.fillStyle = rg; g.fillRect(0, 0, 128, 128);
    _glow = new THREE.CanvasTexture(c);
    _glow.encoding = THREE.sRGBEncoding;
    return _glow;
  }
  function focusPart(p) {
    const bb = new THREE.Box3().setFromObject(p.obj);
    const c = bb.getCenter(new THREE.Vector3());
    const sz = bb.getSize(new THREE.Vector3());
    cam.gx = c.x; cam.gy = c.y; cam.gz = c.z;
    cam.gR = Math.max(.85, Math.min(3.2, Math.max(sz.x, sz.y, sz.z) * 4.2));
  }
  $('dClose').onclick = function () { select(null); };
  $('dFocus').onclick = function () { if (state.sel) focusPart(state.sel); };

  /* 拾取 */
  const ray = new THREE.Raycaster();
  function pick(cx, cy, btn) {
    if (btn === 2) return;
    const r = canvas.getBoundingClientRect();
    ray.setFromCamera(new THREE.Vector2(((cx - r.left) / r.width) * 2 - 1, -((cy - r.top) / r.height) * 2 + 1), camera);
    const hits = ray.intersectObjects(root.children, true);
    for (let i = 0; i < hits.length; i++) {
      if (!hits[i].object.isMesh) continue;
      let o = hits[i].object;
      while (o && o.userData.pid === undefined) o = o.parent;
      if (o && o.userData.pid !== undefined && byId[o.userData.pid]) {
        select(byId[o.userData.pid]);
        return;
      }
    }
    select(null);
  }
  canvas.addEventListener('dblclick', function (e) {
    const r = canvas.getBoundingClientRect();
    ray.setFromCamera(new THREE.Vector2(((e.clientX - r.left) / r.width) * 2 - 1, -((e.clientY - r.top) / r.height) * 2 + 1), camera);
    const hits = ray.intersectObjects(root.children, true);
    for (let i = 0; i < hits.length; i++) {
      let o = hits[i].object;
      if (!o.isMesh) continue;
      while (o && o.userData.pid === undefined) o = o.parent;
      if (o && byId[o.userData.pid]) { select(byId[o.userData.pid]); focusPart(byId[o.userData.pid]); return; }
    }
  });

  /* ============================ 10. 拆解动画 ============================ */
  function ease(t) { return t < .5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2; }
  /* 分层爆炸：每类给一个整层位移，部件再沿自身法向外扩一点 */
  const LAYER = {
    '车架结构': [0, 0, 0],
    '行走驱动': [0, .05, 0],
    '动力电源': [0, .11, 0],
    '控制单元': [0, .26, 0],
    '感知定位': [0, .40, 0],
    '载货人机': [0, .68, 0],
    '紧固件': [0, .63, 0]
  };
  const DISTK = {
    '车架结构': .10, '行走驱动': .42, '动力电源': .30,
    '控制单元': .30, '感知定位': .26, '载货人机': .10, '紧固件': .05
  };
  function updateExplode() {
    const e = ease(state.E);
    parts.forEach(function (p) {
      const d = p.dir, len = Math.sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) || 1;
      const k = p.dist * (DISTK[p.cat] || .5) * e;
      const ly = LAYER[p.cat] || [0, 0, 0];
      p.obj.position.set(
        p.home.x + (d[0] / len) * k + ly[0] * e,
        p.home.y + (d[1] / len) * k + ly[1] * e,
        p.home.z + (d[2] / len) * k + ly[2] * e
      );
    });
    $('pct').textContent = Math.round(state.E * 100) + '%';
    $('sE').textContent = Math.round(state.E * 100) + '%';
    $('range').value = Math.round(state.E * 100);
    cam.gR = 2.85 + e * 1.70;
    cam.gy = .34 + e * .30;
  }
  function setExplode(v) {
    state.Eto = Math.max(0, Math.min(1, v));
    cam.gR = 2.85 + state.Eto * 1.60;
    cam.gy = .36 + state.Eto * .30;
  }
  $('btnExplode').onclick = function () {
    setExplode(state.Eto > .5 ? 0 : 1);
    this.classList.toggle('primary', state.Eto < .5);
  };
  $('btnReset').onclick = function () {
    setExplode(0); select(null);
    cam.gTh = .95; cam.gPh = .92; cam.gR = 2.90; cam.gx = 0; cam.gy = .34; cam.gz = 0;
  };
  $('range').oninput = function () { state.Eto = state.E = this.value / 100; updateExplode(); };

  /* ============================ 11. 视图与显示 ============================ */
  function viewIso() { cam.gTh = .95; cam.gPh = .92; cam.gR = 2.90; cam.gy = .34; }
  function viewFront() { cam.gTh = 0; cam.gPh = 1.44; cam.gR = 2.65; cam.gy = .34; }
  function viewSide() { cam.gTh = Math.PI / 2; cam.gPh = 1.42; cam.gR = 2.65; cam.gy = .34; }
  function viewTop() { cam.gTh = .0; cam.gPh = .20; cam.gR = 3.05; cam.gy = .30; }
  document.querySelectorAll('[data-view]').forEach(function (b) {
    b.onclick = function () {
      const v = b.dataset.view;
      if (v === 'iso') viewIso(); else if (v === 'front') viewFront();
      else if (v === 'side') viewSide(); else viewTop();
    };
  });
  function applyEdge() {
    edgeMat.opacity = state.edge ? THEME[state.theme].edgeOp : 0;
    edgeMat.color = new THREE.Color(state.theme === 'light' ? 0x4a5a72 : 0x0a0f16);
    $('btnEdge').classList.toggle('on', state.edge);
  }
  function applyTheme(name) {
    state.theme = name;
    const th = THEME[name];
    document.body.classList.toggle('light', name === 'light');
    scene.background = new THREE.Color(th.bg);
    scene.fog = new THREE.Fog(th.fog[0], th.fog[1], th.fog[2]);
    scene.environment = ENV[th.env];
    renderer.toneMappingExposure = th.exposure;
    hemi.color.setHex(th.hemi[0]); hemi.groundColor.setHex(th.hemi[1]); hemi.intensity = th.hemi[2];
    key.color.setHex(th.key[0]); key.intensity = th.key[1];
    fill.color.setHex(th.fill[0]); fill.intensity = th.fill[1];
    rim.color.setHex(th.rim[0]); rim.intensity = th.rim[1];
    warm.color.setHex(th.warm[0]); warm.intensity = th.warm[1];
    discM.color.setHex(th.ground);
    discM.roughness = name === 'light' ? .92 : .80;
    discM.metalness = name === 'light' ? .04 : .25;
    grid.material.color = new THREE.Color(th.grid);
    grid.material.opacity = name === 'light' ? .75 : .55;
    ring.material.color.setHex(th.ring); ring.material.opacity = th.ringOp;
    ring2.material.color.setHex(th.ring); ring2.material.opacity = th.ringOp * .5;
    const old = mats; mats = new Map(); old.forEach(function (m) { m.dispose(); });
    root.traverse(function (o) {
      if (!o.isMesh || !o.userData.role) return;
      o.material = M(o.userData.role);
    });
    if (state.sel) { const s = state.sel; state.sel = null; select(s); }
    if (name === 'light') state.edge = true;   // 白模默认开弱边线
    applyEdge();
    $('btnTheme').textContent = name === 'light' ? '深色模式' : '白模模式';
  }
  $('btnTheme').onclick = function () { applyTheme(state.theme === 'dark' ? 'light' : 'dark'); };
  $('btnLabels').onclick = function () {
    state.labels = !state.labels;
    this.classList.toggle('on', state.labels);
  };
  $('btnAuto').onclick = function () {
    state.auto = !state.auto;
    this.classList.toggle('on', state.auto);
  };
  $('btnEdge').onclick = function () { state.edge = !state.edge; applyEdge(); };
  $('btnOrtho').onclick = function () {
    state.ortho = !state.ortho;
    this.classList.toggle('on', state.ortho);
    const p0 = camera.position.clone();
    const asp = innerWidth / innerHeight, hH = cam.r * .355;
    camera = state.ortho
      ? new THREE.OrthographicCamera(-hH * asp, hH * asp, hH, -hH, .05, 100)
      : new THREE.PerspectiveCamera(38, asp, .05, 100);
    camera.position.copy(p0);
  };
  $('btnDim').onclick = function () {
    state.dim = !state.dim;
    dimGroup.visible = state.dim;
    this.classList.toggle('on', state.dim);
  };

  window.addEventListener('keydown', function (e) {
    const k = e.key.toLowerCase();
    if (k === 'r') { $('btnReset').click(); }
    else if (k === 'e') { $('btnExplode').click(); }
    else if (k === 'l') { $('btnLabels').click(); }
    else if (k === 't') { $('btnTheme').click(); }
    else if (k === ' ') { e.preventDefault(); $('btnExplode').click(); }
    else if (k === 'escape') { select(null); }
  });

  window.addEventListener('resize', function () {
    if (camera.isOrthographicCamera) {
      const hH = cam.r * .355;
      camera.left = -hH * (innerWidth / innerHeight); camera.right = hH * (innerWidth / innerHeight);
      camera.top = hH; camera.bottom = -hH;
    } else camera.aspect = innerWidth / innerHeight;
    camera.updateProjectionMatrix();
    renderer.setSize(innerWidth, innerHeight);
  });

  /* ============================ 12. 启动 ============================ */
  buildList();
  applyTheme('dark');
  camUpdate(.016);
  updateExplode();

  (function director() {
    const q = location.search;
    if (q.indexOf('noboot') >= 0) $('boot').style.display = 'none';
    const g = function (k) { const m = q.match(new RegExp('[?&]' + k + '=([^&]+)')); return m ? decodeURIComponent(m[1]) : null; };
    if (g('theme') === 'light') applyTheme('light');
    const e = g('e'); if (e !== null) { state.E = state.Eto = parseFloat(e); updateExplode(); cam.r = cam.gR; cam.ty = cam.gy; }
    const v = g('view'); if (v === 'front') viewFront(); else if (v === 'side') viewSide(); else if (v === 'top') viewTop();
    const s = g('sel'); if (s !== null && byId[s]) { select(byId[s]); }
    if (g('edge') === '1') { state.edge = true; applyEdge(); }
    if (q.indexOf('ortho') >= 0) $('btnOrtho').click();
    if (q.indexOf('dim') >= 0) $('btnDim').click();
    if (q.indexOf('snap') >= 0) {
      cam.th = cam.gTh; cam.ph = cam.gPh; cam.r = cam.gR;
      cam.tx = cam.gx; cam.ty = cam.gy; cam.tz = cam.gz;
      camUpdate(1e-6);
    }
    if (q.indexOf('audit') >= 0) {
      const bad = [];
      scene.traverse(function (o) {
        if (o.isMesh && (!o.material || o.material.type === 'MeshBasicMaterial')) {
          const p = o.parent && o.parent.userData && o.parent.userData.pid;
          bad.push((p || '?') + ':' + o.geometry.type);
        }
      });
      document.title = 'AUDIT ' + bad.length + ' | ' + bad.slice(0, 16).join(' ; ');
    }
    const hit = g('hit');
    if (hit) {
      const xy = hit.split(',').map(Number);
      const rc = new THREE.Raycaster();
      rc.setFromCamera(new THREE.Vector2(xy[0] / innerWidth * 2 - 1, -(xy[1] / innerHeight * 2 - 1)), camera);
      const hs = rc.intersectObjects(scene.children, true).filter(function (o) { return o.object.isMesh; });
      document.title = 'HIT ' + hs.slice(0, 4).map(function (o) {
        let p = o.object, pid = '?';
        while (p) { if (p.userData && p.userData.pid) { pid = p.userData.pid; break; } p = p.parent; }
        return pid + '/' + o.object.geometry.type + '/' + (o.object.material.color ? o.object.material.color.getHexString() : '-');
      }).join(' ; ');
    }
  })();

  let last = performance.now(), frames = 0;
  function loop(now) {
    requestAnimationFrame(loop);
    const dt = Math.min(.05, (now - last) / 1000); last = now;
    if (state.auto) cam.gTh += dt * .28;
    camUpdate(dt);
    if (Math.abs(state.E - state.Eto) > 1e-4) {
      state.E += (state.Eto - state.E) * Math.min(1, dt * 6.5);
      updateExplode();
    }
    if (state.sel && state.sel.glow) {
      const s = 1 + Math.sin(now * .0038) * .05;
      state.sel.glow.scale.set(state.sel.glow.userData.base * s, state.sel.glow.userData.base * s, 1);
    }
    updateLabels();
    renderer.render(scene, camera);
    if (++frames === 3) $('boot').classList.add('off');
  }
  requestAnimationFrame(loop);
  // 兜底：即使首帧很慢（低端设备 / 软件渲染），2.2s 后也撤掉载入层
  setTimeout(function () { $('boot').classList.add('off'); }, 2200);

  window.__bot = {
    parts: parts, state: state, cam: cam, select: select, setExplode: setExplode,
    applyTheme: applyTheme, viewIso: viewIso, viewFront: viewFront, viewSide: viewSide, viewTop: viewTop,
    ready: true
  };

  if (location.search.indexOf('info') >= 0) {
    setTimeout(function () {
      document.title = 'INFO r=' + cam.r.toFixed(2) + ' gR=' + cam.gR.toFixed(2) +
        ' th=' + cam.th.toFixed(2) + ' ph=' + cam.ph.toFixed(2) + ' ty=' + cam.ty.toFixed(2) +
        ' fov=' + camera.fov + ' asp=' + (innerWidth / innerHeight).toFixed(2) +
        ' ortho=' + camera.isOrthographicCamera + ' E=' + state.E.toFixed(2) +
        ' | ' + CAT_ORDER.map(function (c) {
          return c + ':' + parts.filter(function (p) { return p.cat === c; }).length;
        }).join(' ');
    }, 1500);
  }
})();