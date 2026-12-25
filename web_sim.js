/* Interactive 3D Drone Disaster Rescue & Emergency Response Simulator (WebGL / Three.js) */

(function () {
    'use strict';

    // Simulation State
    const state = {
        drone: {
            pos: new THREE.Vector3(0, 15.5, 0),
            vel: new THREE.Vector3(0, 0, 0),
            pitch: 0,
            roll: 0,
            yaw: 0,
            targetPitch: 0,
            targetRoll: 0,
            throttle: 0.5,
            rotorAngle: 0,
            battery: 100,
            spotlightOn: false,
            thermalMode: false,
            medKits: 4,
            foamBombs: 4,
            winchActive: false,
            winchLength: 0,
            rescuedSurvivorIdx: -1,
            collisionWarning: false
        },
        camMode: 0, // 0: Chase, 1: FPV, 2: Thermal Down, 3: Orbit
        orbitDist: 35,
        orbitPitch: 0.4,
        orbitYaw: 0,
        autopilot: {
            active: false,
            target: null, // { type: 'fire' | 'survivor' | 'base', name: string, pos: THREE.Vector3, obj: any }
            phase: 'CRUISE',
            actionTimer: 0,
            statusMsg: 'AI AUTOPILOT STANDBY'
        },
        mission: {
            current: 1,
            timeRemaining: 360,
            score: 0,
            survivorsRescued: 0,
            survivorsTotal: 4,
            firesExtinguished: 0,
            firesTotal: 0,
            complete: false
        },
        keys: {}
    };

    let scene, camera, renderer;
    let droneGroup, rotorMeshes = [], spotlightLight, winchLine, winchHook;
    let buildings = [], survivors = [], fireZones = [], supplyDrops = [], particles = [];
    let targetLockMesh = null;
    let audioCtx = null;
    let droneOscillator = null, droneGain = null;

    // Web Audio Synthesizer
    function initAudio() {
        if (audioCtx) return;
        try {
            const AudioContext = window.AudioContext || window.webkitAudioContext;
            audioCtx = new AudioContext();
            
            droneOscillator = audioCtx.createOscillator();
            droneGain = audioCtx.createGain();
            
            droneOscillator.type = 'sawtooth';
            droneOscillator.frequency.setValueAtTime(95, audioCtx.currentTime);
            
            // Low-pass filter for realistic drone motor hum
            const filter = audioCtx.createBiquadFilter();
            filter.type = 'lowpass';
            filter.frequency.setValueAtTime(380, audioCtx.currentTime);
            
            droneGain.gain.setValueAtTime(0.06, audioCtx.currentTime);
            
            droneOscillator.connect(filter);
            filter.connect(droneGain);
            droneGain.connect(audioCtx.destination);
            droneOscillator.start();
        } catch (e) {
            console.warn('Web Audio not supported', e);
        }
    }

    function playSoundTone(freq, duration, type = 'sine') {
        if (!audioCtx) return;
        try {
            const osc = audioCtx.createOscillator();
            const g = audioCtx.createGain();
            osc.type = type;
            osc.frequency.setValueAtTime(freq, audioCtx.currentTime);
            g.gain.setValueAtTime(0.12, audioCtx.currentTime);
            g.gain.exponentialRampToValueAtTime(0.001, audioCtx.currentTime + duration);
            osc.connect(g);
            g.connect(audioCtx.destination);
            osc.start();
            osc.stop(audioCtx.currentTime + duration);
        } catch (e) {}
    }

    function playSuccessChime() {
        playSoundTone(523.25, 0.1);
        setTimeout(() => playSoundTone(659.25, 0.1), 90);
        setTimeout(() => playSoundTone(783.99, 0.25), 180);
    }

    function playAlarmBeep() {
        playSoundTone(1200, 0.08, 'square');
    }

    function playDropSound() {
        playSoundTone(880, 0.06);
        setTimeout(() => playSoundTone(660, 0.08), 60);
    }

    // Initialize 3D Three.js Scene
    function init3D() {
        const container = document.getElementById('canvas-wrapper');
        scene = new THREE.Scene();
        scene.background = new THREE.Color(0x0a0f18);
        scene.fog = new THREE.FogExp2(0x0a0f18, 0.008);

        camera = new THREE.PerspectiveCamera(60, window.innerWidth / window.innerHeight, 0.2, 1000);
        
        renderer = new THREE.WebGLRenderer({ antialias: true });
        renderer.setSize(window.innerWidth, window.innerHeight);
        renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
        renderer.shadowMap.enabled = true;
        container.appendChild(renderer.domElement);

        // Lights
        const ambientLight = new THREE.AmbientLight(0x2a3848, 0.9);
        scene.add(ambientLight);

        const dirLight = new THREE.DirectionalLight(0xddeeff, 1.2);
        dirLight.position.set(60, 100, 50);
        scene.add(dirLight);

        // Ground & Disaster Roads
        const groundGeo = new THREE.PlaneGeometry(280, 280, 16, 16);
        const groundMat = new THREE.MeshStandardMaterial({ color: 0x161b22, roughness: 0.9 });
        const ground = new THREE.Mesh(groundGeo, groundMat);
        ground.rotation.x = -Math.PI / 2;
        scene.add(ground);

        // Flooded River Basin
        const waterGeo = new THREE.PlaneGeometry(120, 280);
        const waterMat = new THREE.MeshStandardMaterial({
            color: 0x0f3652,
            roughness: 0.2,
            metalness: 0.6,
            transparent: true,
            opacity: 0.78
        });
        const water = new THREE.Mesh(waterGeo, waterMat);
        water.rotation.x = -Math.PI / 2;
        water.position.set(-80, 1.2, 0);
        scene.add(water);

        // Hospital Base Helipad at (0, 0, 0)
        createBaseHospital();

        // City Buildings
        generateDisasterCity();

        // Build 3D Quadcopter Drone Model
        buildDroneModel();

        // Build 3D Holographic Target Lock Reticle
        buildTargetLockReticle();

        // Load Mission 1
        loadMission(1);

        // Resize Listener
        window.addEventListener('resize', onWindowResize);
    }

    function buildTargetLockReticle() {
        targetLockMesh = new THREE.Group();

        // Holographic Target Rings
        const ringGeo = new THREE.RingGeometry(3.2, 3.6, 32);
        const ringMat = new THREE.MeshBasicMaterial({
            color: 0x06b6d4,
            side: THREE.DoubleSide,
            transparent: true,
            opacity: 0.85
        });
        const ring = new THREE.Mesh(ringGeo, ringMat);
        ring.rotation.x = -Math.PI / 2;
        targetLockMesh.add(ring);

        // Rotating Inner Bracket Tick Marks
        const bracketGeo = new THREE.RingGeometry(2.0, 2.3, 4, 1, 0, Math.PI * 0.4);
        const bracketMat = new THREE.MeshBasicMaterial({
            color: 0x00ff88,
            side: THREE.DoubleSide,
            transparent: true,
            opacity: 0.9
        });
        const bracket1 = new THREE.Mesh(bracketGeo, bracketMat);
        bracket1.rotation.x = -Math.PI / 2;
        targetLockMesh.add(bracket1);

        const bracket2 = new THREE.Mesh(bracketGeo, bracketMat);
        bracket2.rotation.x = -Math.PI / 2;
        bracket2.rotation.z = Math.PI;
        targetLockMesh.add(bracket2);

        // Center Floating Octahedron Diamond Indicator
        const centerDiamond = new THREE.Mesh(
            new THREE.OctahedronGeometry(0.7),
            new THREE.MeshBasicMaterial({ color: 0x00ff88, wireframe: true })
        );
        centerDiamond.position.y = 1.2;
        targetLockMesh.add(centerDiamond);

        targetLockMesh.visible = false;
        scene.add(targetLockMesh);
    }

    function createBaseHospital() {
        const baseGeo = new THREE.BoxGeometry(26, 14, 26);
        const baseMat = new THREE.MeshStandardMaterial({ color: 0xe2e8f0, roughness: 0.4 });
        const base = new THREE.Mesh(baseGeo, baseMat);
        base.position.set(0, 7, 0);
        scene.add(base);

        // Helipad Ring & 'H'
        const ringGeo = new THREE.RingGeometry(6.5, 7.2, 32);
        const yellowMat = new THREE.MeshBasicMaterial({ color: 0xfacc15, side: THREE.DoubleSide });
        const ring = new THREE.Mesh(ringGeo, yellowMat);
        ring.rotation.x = -Math.PI / 2;
        ring.position.set(0, 14.05, 0);
        scene.add(ring);

        // Red Cross Markings
        const crossH = new THREE.Mesh(new THREE.PlaneGeometry(5, 1.4), new THREE.MeshBasicMaterial({ color: 0xef4444, side: THREE.DoubleSide }));
        crossH.rotation.x = -Math.PI / 2;
        crossH.position.set(0, 14.06, 0);
        scene.add(crossH);
        const crossV = new THREE.Mesh(new THREE.PlaneGeometry(1.4, 5), new THREE.MeshBasicMaterial({ color: 0xef4444, side: THREE.DoubleSide }));
        crossV.rotation.x = -Math.PI / 2;
        crossV.position.set(0, 14.06, 0);
        scene.add(crossV);

        buildings.push({
            mesh: base,
            pos: new THREE.Vector3(0, 0, 0),
            size: new THREE.Vector3(26, 14, 26),
            isBase: true
        });
    }

    function generateDisasterCity() {
        const halfGrid = 4;
        const spacing = 30;

        for (let gx = -halfGrid; gx <= halfGrid; gx++) {
            for (let gz = -halfGrid; gz <= halfGrid; gz++) {
                if (Math.abs(gx) <= 0 && Math.abs(gz) <= 0) continue; // Base hospital slot

                const bx = gx * spacing + (Math.sin(gx * 7 + gz * 13) * 3);
                const bz = gz * spacing + (Math.cos(gx * 11 + gz * 5) * 3);
                
                const w = 15 + Math.abs(Math.sin(gx * 3)) * 8;
                const d = 15 + Math.abs(Math.cos(gz * 3)) * 8;
                let h = 18 + Math.abs(Math.sin(gx + gz * 4)) * 36;

                const isCollapsed = (Math.abs(gx + gz) % 3 === 0);
                if (isCollapsed) h *= 0.35;

                const bGeo = new THREE.BoxGeometry(w, h, d);
                const color = isCollapsed ? 0x3d352e : 0x243242;
                const bMat = new THREE.MeshStandardMaterial({ color: color, roughness: 0.8 });
                const bMesh = new THREE.Mesh(bGeo, bMat);
                bMesh.position.set(bx, h / 2, bz);

                if (isCollapsed && Math.abs(gx) % 2 === 1) {
                    bMesh.rotation.z = 0.12;
                }

                scene.add(bMesh);

                buildings.push({
                    mesh: bMesh,
                    pos: new THREE.Vector3(bx, 0, bz),
                    size: new THREE.Vector3(w, h, d),
                    isCollapsed: isCollapsed
                });
            }
        }
    }

    function buildDroneModel() {
        droneGroup = new THREE.Group();
        droneGroup.position.copy(state.drone.pos);

        // Carbon chassis
        const bodyGeo = new THREE.BoxGeometry(1.4, 0.35, 1.8);
        const bodyMat = new THREE.MeshStandardMaterial({ color: 0x1e293b, metalness: 0.8, roughness: 0.3 });
        const bodyMesh = new THREE.Mesh(bodyGeo, bodyMat);
        droneGroup.add(bodyMesh);

        // 4 Motor Arms & Rotors
        const armAngles = [Math.PI / 4, 3 * Math.PI / 4, 5 * Math.PI / 4, 7 * Math.PI / 4];
        const armDist = 1.35;

        armAngles.forEach((a, idx) => {
            const armGeo = new THREE.CylinderGeometry(0.06, 0.06, armDist, 8);
            const armMat = new THREE.MeshStandardMaterial({ color: 0x334155 });
            const arm = new THREE.Mesh(armGeo, armMat);
            arm.rotation.z = Math.PI / 2;
            arm.rotation.y = a;
            arm.position.set(Math.cos(a) * (armDist * 0.5), 0.05, Math.sin(a) * (armDist * 0.5));
            droneGroup.add(arm);

            // Motor
            const mx = Math.cos(a) * armDist;
            const mz = Math.sin(a) * armDist;
            const motorGeo = new THREE.CylinderGeometry(0.18, 0.18, 0.22, 12);
            const motorMat = new THREE.MeshStandardMaterial({ color: 0x0f172a, metalness: 0.9 });
            const motor = new THREE.Mesh(motorGeo, motorMat);
            motor.position.set(mx, 0.12, mz);
            droneGroup.add(motor);

            // Rotor Props
            const propGeo = new THREE.BoxGeometry(1.6, 0.02, 0.16);
            const propMat = new THREE.MeshStandardMaterial({
                color: (idx < 2 ? 0x06b6d4 : 0x00ff88),
                transparent: true,
                opacity: 0.85
            });
            const prop = new THREE.Mesh(propGeo, propMat);
            prop.position.set(mx, 0.24, mz);
            droneGroup.add(prop);
            rotorMeshes.push(prop);
        });

        // Gimbal Spotlight
        spotlightLight = new THREE.SpotLight(0xffffff, 2.5, 90, Math.PI / 6, 0.4, 1.5);
        spotlightLight.position.set(0, -0.2, 0.8);
        spotlightLight.target.position.set(0, -10, 15);
        droneGroup.add(spotlightLight);
        droneGroup.add(spotlightLight.target);
        spotlightLight.visible = false;

        // Rescue Winch Cable & Hook
        const lineGeo = new THREE.BufferGeometry().setFromPoints([new THREE.Vector3(0, 0, 0), new THREE.Vector3(0, 0, 0)]);
        const lineMat = new THREE.LineBasicMaterial({ color: 0xfacc15, linewidth: 3 });
        winchLine = new THREE.Line(lineGeo, lineMat);
        winchLine.visible = false;
        scene.add(winchLine);

        const hookGeo = new THREE.SphereGeometry(0.3, 12, 12);
        const hookMat = new THREE.MeshBasicMaterial({ color: 0xef4444 });
        winchHook = new THREE.Mesh(hookGeo, hookMat);
        winchHook.visible = false;
        scene.add(winchHook);

        scene.add(droneGroup);
    }

    // Missions
    function loadMission(num) {
        state.mission.current = num;
        state.mission.score = 0;
        state.mission.complete = false;
        state.mission.survivorsRescued = 0;
        state.mission.firesExtinguished = 0;

        // Disengage autopilot if active
        if (state.autopilot.active) {
            disengageAutopilot();
        }

        // Clear existing survivors and fire zones
        survivors.forEach(s => scene.remove(s.group));
        survivors = [];
        fireZones.forEach(f => scene.remove(f.group));
        fireZones = [];

        const missionText = document.getElementById('mission-text');
        const missionTag = document.getElementById('mission-tag');

        if (num === 1) {
            missionTag.textContent = 'MISSION 1';
            missionText.textContent = 'AIRLIFT 4 ROOFTOP SURVIVORS & DROP EMERGENCY MEDICAL KITS';
            state.mission.timeRemaining = 360; /* 6 Minutes */
            state.mission.survivorsTotal = 4;
            state.mission.firesTotal = 0;

            // Spawn 4 rooftop survivors
            const targets = buildings.filter(b => !b.isBase && b.size.y > 10 && b.size.y < 35).slice(0, 4);
            targets.forEach((b, i) => {
                const sPos = new THREE.Vector3(b.pos.x, b.size.y, b.pos.z);
                createSurvivor(sPos, i % 2 === 0 ? 'CRITICAL' : 'SERIOUS', `Survivor #${i + 1}`);
            });

        } else if (num === 2) {
            missionTag.textContent = 'MISSION 2';
            missionText.textContent = 'SUPPRESS 3 ACTIVE INFERNO ZONES WITH FOAM BOMBS';
            state.mission.timeRemaining = 300; /* 5 Minutes */
            state.mission.survivorsTotal = 0;
            state.mission.firesTotal = 3;

            // Spawn 3 fire zones
            const targets = buildings.filter(b => !b.isBase).slice(2, 5);
            targets.forEach(b => {
                createFireZone(new THREE.Vector3(b.pos.x, b.size.y * 0.5, b.pos.z), 12, b.size.y);
            });

        } else if (num === 3) {
            missionTag.textContent = 'MISSION 3';
            missionText.textContent = 'NIGHT THERMAL FLIR RESCUE: LOCATE 3 FLOOD VICTIMS IN BASIN';
            state.mission.timeRemaining = 420; /* 7 Minutes */
            state.mission.survivorsTotal = 3;
            state.mission.firesTotal = 0;

            // Enable spotlight and thermal mode by default for night mission
            state.drone.spotlightOn = true;
            spotlightLight.visible = true;
            document.getElementById('spotlight-badge').classList.add('active');

            createSurvivor(new THREE.Vector3(-65, 1.6, 20), 'CRITICAL', 'Flood Victim #1');
            createSurvivor(new THREE.Vector3(-85, 1.6, -35), 'CRITICAL', 'Flood Victim #2');
            createSurvivor(new THREE.Vector3(-55, 1.6, -10), 'SERIOUS', 'Raft Survivor');
        }
    }

    function createSurvivor(pos, triage, name) {
        const group = new THREE.Group();
        group.position.copy(pos);

        // Body
        const torso = new THREE.Mesh(new THREE.BoxGeometry(0.5, 0.8, 0.4), new THREE.MeshStandardMaterial({ color: 0x2563eb }));
        torso.position.y = 0.6;
        group.add(torso);

        // Head
        const head = new THREE.Mesh(new THREE.SphereGeometry(0.2, 12, 12), new THREE.MeshStandardMaterial({ color: 0xfbbf24 }));
        head.position.y = 1.15;
        group.add(head);

        const isCrit = (triage === 'CRITICAL');

        // Floating SOS Beacon diamond
        const beaconMat = new THREE.MeshBasicMaterial({ color: isCrit ? 0xef4444 : 0xfacc15 });
        const beacon = new THREE.Mesh(new THREE.OctahedronGeometry(0.45), beaconMat);
        beacon.position.y = 2.0;
        group.add(beacon);

        // 3D Danger Highlighting for Critical Casualties: Distress Beacon Pillar & Perimeter Ring
        let distressPillar = null;
        let distressRing = null;
        if (isCrit) {
            const pillarGeo = new THREE.CylinderGeometry(0.35, 0.55, 30, 16, 1, true);
            const pillarMat = new THREE.MeshBasicMaterial({
                color: 0xef4444,
                transparent: true,
                opacity: 0.25,
                side: THREE.DoubleSide
            });
            distressPillar = new THREE.Mesh(pillarGeo, pillarMat);
            distressPillar.position.y = 15;
            group.add(distressPillar);

            const dRingGeo = new THREE.RingGeometry(2.2, 2.7, 24);
            const dRingMat = new THREE.MeshBasicMaterial({
                color: 0xef4444,
                side: THREE.DoubleSide,
                transparent: true,
                opacity: 0.65
            });
            distressRing = new THREE.Mesh(dRingGeo, dRingMat);
            distressRing.rotation.x = -Math.PI / 2;
            distressRing.position.y = 0.1;
            group.add(distressRing);
        }

        scene.add(group);

        survivors.push({
            group: group,
            pos: pos,
            triage: triage,
            health: 100,
            active: true,
            rescued: false,
            name: name,
            beacon: beacon,
            distressPillar: distressPillar,
            distressRing: distressRing
        });
    }

    function createFireZone(pos, radius, roofTop = null) {
        const group = new THREE.Group();
        group.position.copy(pos);

        const actualRoofTop = roofTop || (pos.y * 2.0);

        // Fire glow light
        const fireLight = new THREE.PointLight(0xff4500, 3.8, radius * 3.0);
        fireLight.position.y = 1.5;
        group.add(fireLight);

        // 3D Danger Highlighting: Glowing Hazard Beacon Pillar ascending into sky
        const beaconGeo = new THREE.CylinderGeometry(radius * 0.85, radius * 1.05, 42, 24, 1, true);
        const beaconMat = new THREE.MeshBasicMaterial({
            color: 0xff2200,
            transparent: true,
            opacity: 0.22,
            side: THREE.DoubleSide
        });
        const beaconPillar = new THREE.Mesh(beaconGeo, beaconMat);
        beaconPillar.position.y = 21;
        group.add(beaconPillar);

        // Pulsing Danger Hazard Boundary Perimeter Ring
        const ringGeo = new THREE.RingGeometry(radius * 0.9, radius * 1.15, 32);
        const ringMat = new THREE.MeshBasicMaterial({
            color: 0xff3b30,
            side: THREE.DoubleSide,
            transparent: true,
            opacity: 0.72
        });
        const hazardRing = new THREE.Mesh(ringGeo, ringMat);
        hazardRing.rotation.x = -Math.PI / 2;
        hazardRing.position.y = 0.2;
        group.add(hazardRing);

        // Dynamic Flame Core
        const flameGeo = new THREE.ConeGeometry(radius * 0.45, radius * 1.2, 12);
        const flameMat = new THREE.MeshBasicMaterial({
            color: 0xff7700,
            transparent: true,
            opacity: 0.85
        });
        const flameCore = new THREE.Mesh(flameGeo, flameMat);
        flameCore.position.y = radius * 0.6;
        group.add(flameCore);

        // Floating Danger Warning Diamond Marker
        const markerMat = new THREE.MeshBasicMaterial({ color: 0xff1100 });
        const marker = new THREE.Mesh(new THREE.OctahedronGeometry(1.4), markerMat);
        marker.position.y = radius + 5.0;
        group.add(marker);

        scene.add(group);

        fireZones.push({
            group: group,
            pos: pos,
            roofTop: actualRoofTop,
            radius: radius,
            intensity: 1.0,
            active: true,
            light: fireLight,
            beaconPillar: beaconPillar,
            hazardRing: hazardRing,
            flameCore: flameCore,
            marker: marker
        });
    }

    // Payload Dropping
    function dropPayload(type) {
        initAudio();
        if (type === 1 && state.drone.medKits > 0) {
            state.drone.medKits--;
            document.getElementById('med-count').textContent = `${state.drone.medKits} AVAILABLE`;
            playDropSound();

            const crate = new THREE.Mesh(new THREE.BoxGeometry(0.8, 0.8, 0.8), new THREE.MeshStandardMaterial({ color: 0xf8fafc }));
            crate.position.copy(state.drone.pos);
            scene.add(crate);

            supplyDrops.push({
                mesh: crate,
                pos: crate.position,
                vel: new THREE.Vector3(state.drone.vel.x * 0.3, -3.5, state.drone.vel.z * 0.3),
                type: 1,
                active: true
            });

        } else if (type === 2 && state.drone.foamBombs > 0) {
            state.drone.foamBombs--;
            document.getElementById('foam-count').textContent = `${state.drone.foamBombs} AVAILABLE`;
            playDropSound();

            const bomb = new THREE.Mesh(new THREE.CylinderGeometry(0.3, 0.3, 0.9, 12), new THREE.MeshStandardMaterial({ color: 0xef4444 }));
            bomb.position.copy(state.drone.pos);
            scene.add(bomb);

            supplyDrops.push({
                mesh: bomb,
                pos: bomb.position,
                vel: new THREE.Vector3(state.drone.vel.x * 0.4, -9.8, state.drone.vel.z * 0.4),
                type: 2,
                active: true
            });
        }
    }

    function toggleWinch() {
        initAudio();
        state.drone.winchActive = !state.drone.winchActive;
        const badge = document.getElementById('winch-badge');
        if (state.drone.winchActive) {
            badge.textContent = 'WINCH: DEPLOYED [SPACE]';
            badge.classList.add('active');
            winchLine.visible = true;
            winchHook.visible = true;
            playDropSound();
        } else {
            badge.textContent = 'WINCH: STOWED [SPACE]';
            badge.classList.remove('active');
        }
    }

    // ==========================================
    // AUTONOMOUS AI AUTOPILOT SYSTEM
    // ==========================================

    // Safe clearance helpers
    function getSafeAltitudeAt(x, z, margin = 6.0) {
        let maxTop = 0;
        for (const b of buildings) {
            const hx = b.size.x * 0.5 + 3.0;
            const hz = b.size.z * 0.5 + 3.0;
            if (Math.abs(x - b.pos.x) < hx && Math.abs(z - b.pos.z) < hz) {
                if (b.size.y > maxTop) maxTop = b.size.y;
            }
        }
        return Math.max(maxTop + margin, 15.5);
    }

    function getPathClearanceAltitude(startPos, endPos, targetSafeAlt) {
        let maxBuildingH = 0;
        const dx = endPos.x - startPos.x;
        const dz = endPos.z - startPos.z;
        const lenSq = dx * dx + dz * dz;

        for (const b of buildings) {
            if (b.isBase) continue;
            let t = 0;
            if (lenSq > 0.001) {
                t = ((b.pos.x - startPos.x) * dx + (b.pos.z - startPos.z) * dz) / lenSq;
                t = Math.max(0, Math.min(1, t));
            }
            const projX = startPos.x + t * dx;
            const projZ = startPos.z + t * dz;
            const distToPath = Math.hypot(b.pos.x - projX, b.pos.z - projZ);
            const radius = Math.max(b.size.x, b.size.z) * 0.6 + 3.5;
            if (distToPath < radius) {
                if (b.size.y > maxBuildingH) {
                    maxBuildingH = b.size.y;
                }
            }
        }
        const safeCorridorAlt = maxBuildingH > 0 ? (maxBuildingH + 7.0) : 26.0;
        return Math.max(safeCorridorAlt, targetSafeAlt);
    }

    function findBestHazardTarget() {
        const dronePos = state.drone.pos;

        // If carrying a survivor, base helipad is the sole destination
        if (state.drone.rescuedSurvivorIdx >= 0) {
            return {
                type: 'base',
                name: 'Hospital Base Helipad',
                pos: new THREE.Vector3(0, 15.5, 0),
                obj: null
            };
        }

        let bestTarget = null;
        let minDist = Infinity;

        // Priority 1: Active fire zones (extreme hazard)
        fireZones.forEach((fz, idx) => {
            if (!fz.active) return;
            const dist = dronePos.distanceTo(fz.pos);
            if (dist < minDist) {
                minDist = dist;
                bestTarget = {
                    type: 'fire',
                    name: `Inferno Zone #${idx + 1}`,
                    pos: fz.pos,
                    obj: fz
                };
            }
        });

        if (bestTarget) return bestTarget;

        // Priority 2: Critical triage survivors
        survivors.forEach((sv, idx) => {
            if (!sv.active || sv.rescued) return;
            const weight = (sv.triage === 'CRITICAL') ? 0.6 : 1.0;
            const dist = dronePos.distanceTo(sv.pos) * weight;
            if (dist < minDist) {
                minDist = dist;
                bestTarget = {
                    type: 'survivor',
                    name: sv.name || `Survivor #${idx + 1}`,
                    pos: sv.pos,
                    obj: sv
                };
            }
        });

        if (bestTarget) return bestTarget;

        // Priority 3: Return to Hospital Helipad
        return {
            type: 'base',
            name: 'Hospital Base Helipad',
            pos: new THREE.Vector3(0, 15.5, 0),
            obj: null
        };
    }

    function toggleAutopilot(manualTarget = null) {
        initAudio();
        if (state.autopilot.active) {
            disengageAutopilot('AUTOPILOT DISENGAGED (MANUAL MODE)');
        } else {
            engageAutopilot(manualTarget);
        }
    }

    function engageAutopilot(manualTarget = null) {
        initAudio();
        // Clear manual keys to prevent instantaneous override
        state.keys['KeyW'] = false;
        state.keys['KeyS'] = false;
        state.keys['KeyA'] = false;
        state.keys['KeyD'] = false;
        state.keys['ArrowUp'] = false;
        state.keys['ArrowDown'] = false;
        state.keys['ArrowLeft'] = false;
        state.keys['ArrowRight'] = false;
        state.keys['ShiftLeft'] = false;
        state.keys['ShiftRight'] = false;
        state.keys['ControlLeft'] = false;
        state.keys['ControlRight'] = false;

        const target = manualTarget || findBestHazardTarget();

        state.autopilot.active = true;
        state.autopilot.target = target;
        state.autopilot.phase = 'ENGAGING';
        state.autopilot.actionTimer = 0;
        state.autopilot.statusMsg = `AI AUTOPILOT LOCKED • TARGET: ${target.name.toUpperCase()}`;

        playSuccessChime();
        playSoundTone(880, 0.15, 'triangle');

        const hudBanner = document.getElementById('autopilot-hud');
        if (hudBanner) hudBanner.classList.remove('hidden');

        const badge = document.getElementById('autopilot-badge');
        if (badge) {
            badge.textContent = 'AUTOPILOT: ON [P]';
            badge.classList.add('active');
        }

        const btn = document.getElementById('btn-autopilot');
        if (btn) btn.classList.add('active');

        const dangerAlert = document.getElementById('danger-alert');
        if (dangerAlert) dangerAlert.classList.add('hidden');
    }

    function disengageAutopilot(reason = 'AUTOPILOT DISENGAGED') {
        if (!state.autopilot.active) return;
        state.autopilot.active = false;
        state.autopilot.target = null;
        if (targetLockMesh) targetLockMesh.visible = false;

        playSoundTone(330, 0.2, 'sawtooth');

        const hudBanner = document.getElementById('autopilot-hud');
        if (hudBanner) hudBanner.classList.add('hidden');

        const badge = document.getElementById('autopilot-badge');
        if (badge) {
            badge.textContent = 'AUTOPILOT: OFF [P]';
            badge.classList.remove('active');
        }

        const btn = document.getElementById('btn-autopilot');
        if (btn) btn.classList.remove('active');
    }

    function updateAutopilot(dt) {
        const drone = state.drone;
        const ap = state.autopilot;
        if (!ap.active) return;

        // 1. Target validation and automatic re-tasking
        if (!ap.target || 
            (ap.target.type === 'fire' && !ap.target.obj.active) || 
            (ap.target.type === 'survivor' && (!ap.target.obj.active || ap.target.obj.rescued))) {
            
            const nextTarget = findBestHazardTarget();
            if (nextTarget) {
                ap.target = nextTarget;
                ap.actionTimer = 0;
                ap.phase = 'ENGAGING';
                ap.statusMsg = `AI AUTOPILOT RETASKED • TARGET: ${nextTarget.name.toUpperCase()}`;
            } else {
                ap.target = {
                    type: 'base',
                    name: 'Hospital Base Helipad',
                    pos: new THREE.Vector3(0, 15.5, 0),
                    obj: null
                };
            }
        }

        const targetPos = ap.target.pos;
        const dx = targetPos.x - drone.pos.x;
        const dz = targetPos.z - drone.pos.z;
        const dist2D = Math.hypot(dx, dz);

        // Update 3D holographic target lock reticle mesh position
        if (targetLockMesh) {
            targetLockMesh.visible = true;
            targetLockMesh.position.set(targetPos.x, targetPos.y + 0.5, targetPos.z);
            targetLockMesh.rotation.y += 2.0 * dt;
        }

        // 2. Heading guidance (smooth yaw towards target)
        let desiredYaw = Math.atan2(dx, dz) * (180 / Math.PI);
        let yawDiff = ((desiredYaw - drone.yaw + 540) % 360) - 180;
        const turnRate = dist2D > 2.5 ? 85.0 : 45.0;
        drone.yaw += THREE.MathUtils.clamp(yawDiff * 3.5 * dt, -turnRate * dt, turnRate * dt);
        if (drone.yaw >= 360) drone.yaw -= 360;
        if (drone.yaw < 0) drone.yaw += 360;

        // 3. Target safe clearance altitude
        let targetSafeAlt = 26.0;
        if (ap.target.type === 'fire') {
            const roofH = (ap.target.obj && ap.target.obj.roofTop) ? ap.target.obj.roofTop : (targetPos.y * 2.0);
            targetSafeAlt = Math.max(roofH + 7.5, getSafeAltitudeAt(targetPos.x, targetPos.z, 7.5));
        } else if (ap.target.type === 'survivor') {
            targetSafeAlt = Math.max(targetPos.y + 4.8, getSafeAltitudeAt(targetPos.x, targetPos.z, 4.8));
        } else if (ap.target.type === 'base') {
            targetSafeAlt = (dist2D < 4.0) ? 15.5 : 24.0;
        }

        // Corridor clearance altitude for cruising across city
        const corridorAlt = getPathClearanceAltitude(drone.pos, targetPos, targetSafeAlt);

        let desiredAlt = targetSafeAlt;
        if (dist2D > 14.0) {
            desiredAlt = corridorAlt;
        } else if (dist2D > 3.2) {
            const blend = (dist2D - 3.2) / 10.8; // 0 at 3.2m, 1 at 14m
            desiredAlt = targetSafeAlt + (corridorAlt - targetSafeAlt) * blend;
        }

        // 4. Closed-loop PD Altitude Controller with tilt feedforward
        const altError = desiredAlt - drone.pos.y;
        const radPitch = drone.pitch * (Math.PI / 180);
        const radRoll = drone.roll * (Math.PI / 180);
        const tiltCos = Math.max(0.65, Math.cos(radPitch) * Math.cos(radRoll));
        const hoverThrottle = (9.81 / 16.5) / tiltCos; // ~0.595 when level

        // PD loop: Kp = 0.10, Kd = 0.15 on velocity
        const throttleDelta = altError * 0.10 - drone.vel.y * 0.15;
        drone.throttle = THREE.MathUtils.clamp(hoverThrottle + throttleDelta, 0.18, 0.92);

        // 5. Horizontal Guidance (Body-frame PD velocity controller)
        const radYaw = drone.yaw * (Math.PI / 180);
        const fwdX = Math.sin(radYaw);
        const fwdZ = Math.cos(radYaw);
        const rightX = Math.cos(radYaw);
        const rightZ = -Math.sin(radYaw);

        const fwdVel = drone.vel.x * fwdX + drone.vel.z * fwdZ;
        const rightVel = drone.vel.x * rightX + drone.vel.z * rightZ;

        // Heading alignment factor (reduce forward thrust if turned away from target)
        const headingCos = Math.max(0, Math.cos(yawDiff * (Math.PI / 180)));

        // Climb-out safety: if still climbing well below desired clearance, cap horizontal speed
        const verticalClearanceNeeded = Math.max(0, desiredAlt - drone.pos.y);
        const climbSpeedCap = (verticalClearanceNeeded > 6.0) ? 4.0 : 13.0;

        if (dist2D > 14.0) {
            ap.phase = 'CRUISE';
            ap.statusMsg = `TRANSIT TO ${ap.target.name.toUpperCase()} (RANGE: ${dist2D.toFixed(0)}m • ALT: ${drone.pos.y.toFixed(0)}m)`;
            const desiredSpeed = Math.min(13.0, climbSpeedCap) * headingCos;
            drone.targetPitch = THREE.MathUtils.clamp((desiredSpeed - fwdVel) * 1.6, -6, 14);
            drone.targetRoll = THREE.MathUtils.clamp(-rightVel * 1.8, -6, 6);
        } else if (dist2D > 3.5) {
            ap.phase = 'APPROACH';
            ap.statusMsg = `DECELERATING & LINING UP (RANGE: ${dist2D.toFixed(1)}m)`;
            const desiredSpeed = Math.min(5.5, dist2D * 0.45) * headingCos;
            drone.targetPitch = THREE.MathUtils.clamp((desiredSpeed - fwdVel) * 2.0, -9, 10);
            drone.targetRoll = THREE.MathUtils.clamp(-rightVel * 2.2, -6, 6);
        } else {
            // Station Keeping / Hover Lock (< 3.5m)
            ap.phase = 'HOVER LOCKED';
            const localZ = dx * fwdX + dz * fwdZ;
            const localX = dx * rightX + dz * rightZ;

            drone.targetPitch = THREE.MathUtils.clamp(localZ * 2.0 - fwdVel * 2.4, -8, 8);
            drone.targetRoll = THREE.MathUtils.clamp(localX * 2.0 - rightVel * 2.4, -8, 8);

            drone.vel.x *= (1 - 0.70 * dt);
            drone.vel.z *= (1 - 0.70 * dt);

            // 6. Autonomous Situational Interventions
            if (ap.target.type === 'fire') {
                ap.phase = 'SUPPRESSION';
                ap.actionTimer += dt;
                ap.statusMsg = `HOVER LOCKED OVER INFERNO • DROPPING FOAM BOMB (${Math.max(0, (0.8 - ap.actionTimer)).toFixed(1)}s)`;
                if (ap.actionTimer >= 0.8) {
                    ap.actionTimer = 0;
                    if (drone.foamBombs > 0) {
                        dropPayload(2);
                    }
                }
            } else if (ap.target.type === 'survivor') {
                ap.phase = 'RESCUE';
                ap.actionTimer += dt;

                if (drone.rescuedSurvivorIdx < 0) {
                    ap.statusMsg = 'HOVER LOCKED OVER CASUALTY • DEPLOYING WINCH HOIST';
                    if (!drone.winchActive) {
                        toggleWinch();
                    }
                    // Drop medical aid kit if critical and not already dropped
                    if (ap.target.obj.triage === 'CRITICAL' && drone.medKits > 0 && ap.actionTimer >= 0.5 && ap.actionTimer < 1.0) {
                        dropPayload(1);
                        ap.statusMsg = 'DROPPING MEDICAL AID KIT & LOWERING HOOK';
                    }
                } else {
                    // Survivor hooked! Immediately return to Base Helipad
                    ap.statusMsg = 'CASUALTY SECURED ON HOIST! RETURNING TO HOSPITAL HELIPAD...';
                    ap.target = {
                        type: 'base',
                        name: 'Hospital Base Helipad',
                        pos: new THREE.Vector3(0, 15.5, 0),
                        obj: null
                    };
                    ap.actionTimer = 0;
                }
            } else if (ap.target.type === 'base') {
                if (drone.rescuedSurvivorIdx >= 0) {
                    ap.phase = 'EVACUATION';
                    ap.statusMsg = 'APPROACHING HOSPITAL HELIPAD WITH CASUALTY';
                } else {
                    // Survivor was dropped off (or returned empty). Check if more casualties remain!
                    const nextTarget = findBestHazardTarget();
                    if (nextTarget && nextTarget.type !== 'base') {
                        ap.phase = 'RE-TASKING';
                        ap.actionTimer += dt;
                        ap.statusMsg = `CASUALTY ADMITTED • RE-TASKING TO ${nextTarget.name.toUpperCase()} (${Math.max(0, 1.2 - ap.actionTimer).toFixed(1)}s)`;
                        if (ap.actionTimer >= 1.2) {
                            ap.actionTimer = 0;
                            ap.target = nextTarget;
                            ap.phase = 'ENGAGING';
                            ap.statusMsg = `AI AUTOPILOT LOCKED • TARGET: ${nextTarget.name.toUpperCase()}`;
                            playSuccessChime();
                        }
                    } else {
                        ap.phase = 'MISSION COMPLETE';
                        ap.statusMsg = 'ALL DISASTER HAZARDS RESOLVED • HELIPAD TOUCHDOWN & SECURED';
                        if (dist2D < 2.5 && Math.abs(drone.pos.y - 15.5) < 1.0) {
                            drone.throttle = 0.48; // Soft touchdown
                        }
                    }
                }
            }
        }
    }

    // Physics & Controls Update
    function updatePhysics(dt) {
        const drone = state.drone;

        // Battery drain reduced for extended missions
        if (drone.battery > 0) {
            let drain = 0.015 * dt;
            if (drone.throttle > 0.6) drain *= 1.8;
            if (drone.spotlightOn) drain *= 1.3;
            drone.battery = Math.max(0, drone.battery - drain);
        } else {
            drone.throttle = 0;
        }

        // Throttle audio frequency modulation
        if (droneOscillator && audioCtx) {
            droneOscillator.frequency.setValueAtTime(80 + drone.throttle * 140, audioCtx.currentTime);
        }

        // Flight Inputs
        let pitchIn = 0, rollIn = 0, yawIn = 0, throttleIn = 0;

        if (state.keys['KeyW']) pitchIn += 1;
        if (state.keys['KeyS']) pitchIn -= 1;
        if (state.keys['KeyA']) rollIn -= 1;
        if (state.keys['KeyD']) rollIn += 1;
        if (state.keys['ArrowLeft'])  yawIn -= 1;
        if (state.keys['ArrowRight']) yawIn += 1;
        if (state.keys['ShiftLeft'] || state.keys['ShiftRight'] || state.keys['ArrowUp'])   throttleIn += 1;
        if (state.keys['ControlLeft'] || state.keys['ControlRight'] || state.keys['ArrowDown']) throttleIn -= 1;

        // Check Pilot Manual Control Override
        const hasManualInput = (pitchIn !== 0 || rollIn !== 0 || yawIn !== 0 || throttleIn !== 0);
        if (hasManualInput && state.autopilot.active) {
            disengageAutopilot('MANUAL OVERRIDE: PILOT INPUT DETECTED');
        }

        if (state.autopilot.active) {
            updateAutopilot(dt);
        } else {
            // Manual flight control response
            drone.targetPitch = pitchIn * 14;
            drone.targetRoll  = rollIn * 14;
            drone.yaw += yawIn * 42 * dt;
            drone.throttle = Math.min(1.0, Math.max(0.0, drone.throttle + throttleIn * 0.65 * dt));
        }

        drone.pitch += (drone.targetPitch - drone.pitch) * 6 * dt;
        drone.roll  += (drone.targetRoll - drone.roll)   * 6 * dt;

        // Animate hazard danger beacons & rings
        const animTime = performance.now() * 0.003;
        fireZones.forEach(fz => {
            if (!fz.active) return;
            if (fz.hazardRing) {
                const s = 1.0 + Math.sin(animTime * 3) * 0.12;
                fz.hazardRing.scale.set(s, s, s);
                fz.hazardRing.rotation.z += dt * 0.4;
            }
            if (fz.beaconPillar) {
                fz.beaconPillar.material.opacity = 0.18 + Math.sin(animTime * 4) * 0.09;
            }
            if (fz.marker) {
                fz.marker.rotation.y += dt * 2.0;
                fz.marker.position.y = fz.radius + 5.0 + Math.sin(animTime * 3) * 0.5;
            }
            if (fz.flameCore) {
                const fs = 0.9 + Math.random() * 0.25;
                fz.flameCore.scale.set(fs, fs * 1.1, fs);
            }
        });

        survivors.forEach(sv => {
            if (!sv.active || sv.rescued) return;
            if (sv.distressRing) {
                const s = 1.0 + Math.sin(animTime * 4) * 0.18;
                sv.distressRing.scale.set(s, s, s);
            }
            if (sv.distressPillar) {
                sv.distressPillar.material.opacity = 0.20 + Math.sin(animTime * 5) * 0.10;
            }
            if (sv.beacon) {
                sv.beacon.rotation.y += dt * 2.5;
                sv.beacon.position.y = 2.0 + Math.sin(animTime * 3) * 0.25;
            }
        });

        // Rotor spin animation
        drone.rotorAngle += (1500 + drone.throttle * 3000) * dt;
        rotorMeshes.forEach((mesh, idx) => {
            mesh.rotation.y = drone.rotorAngle * (idx % 2 === 0 ? 1 : -1);
        });

        // 6-DOF Aerodynamic forces
        const radYaw = drone.yaw * (Math.PI / 180);
        const radPitch = drone.pitch * (Math.PI / 180);
        const radRoll = drone.roll * (Math.PI / 180);

        const thrust = drone.throttle * 16.5; // m/s^2
        const forwardX = Math.sin(radYaw);
        const forwardZ = Math.cos(radYaw);
        const rightX = Math.cos(radYaw);
        const rightZ = -Math.sin(radYaw);

        const speedDamp = 0.60;
        const accX = (forwardX * Math.sin(radPitch) + rightX * Math.sin(radRoll)) * thrust * speedDamp;
        const accZ = (forwardZ * Math.sin(radPitch) + rightZ * Math.sin(radRoll)) * thrust * speedDamp;
        const accY = Math.cos(radPitch) * Math.cos(radRoll) * thrust - 9.81;

        drone.vel.x += accX * dt;
        drone.vel.y += accY * dt;
        drone.vel.z += accZ * dt;

        drone.vel.x -= drone.vel.x * 0.80 * dt;
        drone.vel.y -= drone.vel.y * 0.35 * dt;
        drone.vel.z -= drone.vel.z * 0.80 * dt;

        drone.pos.addScaledVector(drone.vel, dt);

        // Minimum Altitude (Ground / Helipad level)
        if (drone.pos.y < 0.6) {
            drone.pos.y = 0.6;
            if (drone.vel.y < 0) drone.vel.y = 0;
        }

        // Bounding Box Obstacle Collision Detection
        drone.collisionWarning = false;
        buildings.forEach(b => {
            const hx = b.size.x * 0.5;
            const hz = b.size.z * 0.5;
            const topY = b.size.y;

            if (Math.abs(drone.pos.x - b.pos.x) < hx + 3 &&
                Math.abs(drone.pos.z - b.pos.z) < hz + 3 &&
                drone.pos.y < topY + 4) {
                drone.collisionWarning = true;
            }

            if (drone.pos.x >= b.pos.x - hx - 1.2 && drone.pos.x <= b.pos.x + hx + 1.2 &&
                drone.pos.z >= b.pos.z - hz - 1.2 && drone.pos.z <= b.pos.z + hz + 1.2 &&
                drone.pos.y <= topY + 0.2 && drone.pos.y >= 0) {
                
                if (drone.pos.y >= topY - 1.0 && drone.vel.y <= 0) {
                    drone.pos.y = topY + 0.6;
                    drone.vel.y = 0;
                } else {
                    const pushX = (drone.pos.x > b.pos.x ? 1 : -1) * 0.8;
                    const pushZ = (drone.pos.z > b.pos.z ? 1 : -1) * 0.8;
                    drone.pos.x += pushX;
                    drone.pos.z += pushZ;
                    drone.vel.x *= -0.3;
                    drone.vel.z *= -0.3;
                    playAlarmBeep();
                }
            }
        });

        // Update 3D drone mesh transformation
        droneGroup.position.copy(drone.pos);
        droneGroup.rotation.set(0, 0, 0);
        droneGroup.rotation.y = radYaw;
        droneGroup.rotation.x = radPitch;
        droneGroup.rotation.z = radRoll;

        // Winch Cable Physics
        if (drone.winchActive) {
            if (drone.winchLength < 16) drone.winchLength += 5 * dt;
        } else {
            if (drone.winchLength > 0) {
                drone.winchLength -= 7 * dt;
                if (drone.winchLength <= 0) {
                    drone.winchLength = 0;
                    winchLine.visible = false;
                    winchHook.visible = false;
                }
            }
        }

        if (winchLine.visible) {
            const hookPos = new THREE.Vector3(drone.pos.x, drone.pos.y - drone.winchLength, drone.pos.z);
            winchHook.position.copy(hookPos);
            winchLine.geometry.setFromPoints([drone.pos, hookPos]);

            // Check Hooking Survivor
            if (drone.rescuedSurvivorIdx < 0) {
                survivors.forEach((s, i) => {
                    if (s.active && !s.rescued && hookPos.distanceTo(s.pos) < 3.2) {
                        drone.rescuedSurvivorIdx = i;
                        playSuccessChime();
                    }
                });
            } else {
                // Attached survivor follows hook
                const surv = survivors[drone.rescuedSurvivorIdx];
                surv.group.position.copy(hookPos);

                // Delivered to Hospital Base Helipad at (0, 14, 0)
                if (drone.pos.distanceTo(new THREE.Vector3(0, 14.5, 0)) < 8 && drone.pos.y < 20) {
                    surv.rescued = true;
                    surv.active = false;
                    scene.remove(surv.group);
                    state.mission.survivorsRescued++;
                    state.mission.score += 500;
                    drone.rescuedSurvivorIdx = -1;
                    toggleWinch();
                    playSuccessChime();

                    if (state.mission.survivorsRescued >= state.mission.survivorsTotal) {
                        state.mission.complete = true;
                        playSuccessChime();
                    }
                }
            }
        }

        // Supply Drops Physics
        supplyDrops.forEach(d => {
            if (!d.active) return;
            d.pos.addScaledVector(d.vel, dt);

            // Ground or building roof impact detection
            let impactY = 1.0;
            let impacted = (d.pos.y <= 1.0);

            if (!impacted) {
                for (const b of buildings) {
                    const hx = b.size.x * 0.5;
                    const hz = b.size.z * 0.5;
                    if (d.pos.x >= b.pos.x - hx && d.pos.x <= b.pos.x + hx &&
                        d.pos.z >= b.pos.z - hz && d.pos.z <= b.pos.z + hz) {
                        if (d.pos.y <= b.size.y + 0.4) {
                            impacted = true;
                            impactY = b.size.y;
                            break;
                        }
                    }
                }
            }

            if (impacted) {
                d.active = false;
                scene.remove(d.mesh);

                if (d.type === 1) {
                    // Medical Kit: Check survivors proximity
                    survivors.forEach(s => {
                        const dist2D = Math.hypot(d.pos.x - s.pos.x, d.pos.z - s.pos.z);
                        if (s.active && !s.rescued && dist2D < 9.0 && Math.abs(impactY - s.pos.y) < 6.0) {
                            s.triage = 'STABLE';
                            s.health = 100;
                            s.beacon.material.color.setHex(0x00ff88);
                            if (s.distressPillar) s.distressPillar.visible = false;
                            if (s.distressRing) s.distressRing.visible = false;
                            state.mission.score += 250;
                            playSuccessChime();
                        }
                    });
                } else if (d.type === 2) {
                    // Foam Suppressant: Check fire zones
                    fireZones.forEach(f => {
                        const dist2D = Math.hypot(d.pos.x - f.pos.x, d.pos.z - f.pos.z);
                        if (f.active && dist2D < f.radius + 6.0) {
                            f.intensity -= 0.6;
                            if (f.intensity <= 0.1) {
                                f.active = false;
                                scene.remove(f.group);
                                state.mission.firesExtinguished++;
                                state.mission.score += 350;
                                playSuccessChime();

                                if (state.mission.firesExtinguished >= state.mission.firesTotal) {
                                    state.mission.complete = true;
                                    playSuccessChime();
                                }
                            }
                        }
                    });
                }
            }
        });

        // Mission timer
        if (!state.mission.complete && state.mission.timeRemaining > 0) {
            state.mission.timeRemaining -= dt;
        }

        // Update Camera
        updateCamera();
    }

    function updateCamera() {
        const drone = state.drone;
        const radYaw = drone.yaw * (Math.PI / 180);

        if (state.camMode === 0) {
            // Chase Cam
            const dist = 10;
            const height = 4.2;
            const cx = drone.pos.x - Math.sin(radYaw) * dist;
            const cy = Math.max(1.2, drone.pos.y + height);
            const cz = drone.pos.z - Math.cos(radYaw) * dist;

            camera.position.set(cx, cy, cz);
            camera.lookAt(drone.pos.x, drone.pos.y + 0.5, drone.pos.z);

        } else if (state.camMode === 1) {
            // FPV Cockpit Cam
            const nx = drone.pos.x + Math.sin(radYaw) * 0.8;
            const ny = drone.pos.y + 0.15;
            const nz = drone.pos.z + Math.cos(radYaw) * 0.8;

            camera.position.set(nx, ny, nz);
            const tx = nx + Math.sin(radYaw) * 20;
            const ty = ny - Math.sin(drone.pitch * (Math.PI / 180)) * 20;
            const tz = nz + Math.cos(radYaw) * 20;
            camera.lookAt(tx, ty, tz);

        } else if (state.camMode === 2) {
            // Downward FLIR Rescue Cam
            camera.position.set(drone.pos.x, drone.pos.y - 0.2, drone.pos.z);
            camera.lookAt(drone.pos.x, 0, drone.pos.z);

        } else {
            // Tactical Orbit Cam
            const ox = drone.pos.x + Math.sin(state.orbitYaw) * state.orbitDist;
            const oy = drone.pos.y + Math.sin(state.orbitPitch) * state.orbitDist;
            const oz = drone.pos.z + Math.cos(state.orbitYaw) * state.orbitDist;

            camera.position.set(ox, oy, oz);
            camera.lookAt(drone.pos.x, drone.pos.y, drone.pos.z);
        }
    }

    // Update HUD Avionics DOM
    function updateHUD() {
        const drone = state.drone;

        // Airspeed, Alt, Heading
        const speed = Math.round(drone.vel.length() * 3.6);
        document.getElementById('tape-speed').textContent = speed < 10 ? '0' + speed : speed;
        document.getElementById('tape-alt').textContent = drone.pos.y.toFixed(1);
        const hdg = Math.round(((drone.yaw % 360) + 360) % 360);
        document.getElementById('tape-heading').textContent = `${hdg}°`;

        // Throttle
        const thPct = Math.round(drone.throttle * 100);
        document.getElementById('tape-throttle').textContent = `${thPct}%`;
        document.getElementById('throttle-fill').style.height = `${thPct}%`;

        // Battery
        const batPct = Math.round(drone.battery);
        const batFill = document.getElementById('battery-fill');
        const batText = document.getElementById('battery-text');
        batText.textContent = `${batPct}%`;
        batFill.style.width = `${batPct}%`;
        batFill.className = 'bar-meter-fill ' + (batPct > 50 ? 'battery-high' : batPct > 20 ? 'battery-mid' : 'battery-low');

        // Artificial Horizon rotation
        const horizon = document.getElementById('artificial-horizon');
        if (horizon) {
            horizon.style.transform = `translateY(${drone.pitch * 2.2}px) rotate(${drone.roll}deg)`;
        }

        // Collision Warning
        const warn = document.getElementById('collision-warning');
        if (drone.collisionWarning) warn.classList.remove('hidden');
        else warn.classList.add('hidden');

        // Active Hazards & Threats Calculation
        const activeFires = fireZones.filter(fz => fz.active);
        const activeCritSurv = survivors.filter(sv => sv.active && !sv.rescued && sv.triage === 'CRITICAL');
        const threatCount = activeFires.length + activeCritSurv.length;

        // Radar Threat Tag
        const threatTag = document.getElementById('radar-threat-tag');
        if (threatTag) {
            threatTag.textContent = threatCount > 0 ? `${threatCount} HAZARDS` : 'ALL CLEAR';
            threatTag.className = 'threat-tag' + (threatCount === 0 ? ' zero' : '');
        }

        // Danger Proximity / Detection Alert Banner
        const dangerAlert = document.getElementById('danger-alert');
        const dangerDesc = document.getElementById('danger-desc');
        if (dangerAlert && dangerDesc) {
            if (!state.autopilot.active && threatCount > 0) {
                // Find closest threat
                let nearestThreat = null;
                let nearestDist = Infinity;
                activeFires.forEach((fz, i) => {
                    const d = drone.pos.distanceTo(fz.pos);
                    if (d < nearestDist) {
                        nearestDist = d;
                        nearestThreat = { type: 'fire', name: `Inferno Zone #${i + 1}`, pos: fz.pos, dist: d };
                    }
                });
                activeCritSurv.forEach((sv, i) => {
                    const d = drone.pos.distanceTo(sv.pos);
                    if (d < nearestDist) {
                        nearestDist = d;
                        nearestThreat = { type: 'survivor', name: sv.name, pos: sv.pos, dist: d };
                    }
                });

                if (nearestThreat && nearestDist < 160) {
                    dangerAlert.classList.remove('hidden');
                    dangerDesc.textContent = `${nearestThreat.name.toUpperCase()} active in sector (${nearestThreat.dist.toFixed(0)}m). Autopilot ready.`;
                } else {
                    dangerAlert.classList.add('hidden');
                }
            } else {
                dangerAlert.classList.add('hidden');
            }
        }

        // AI Autopilot Avionics HUD Display
        const apHud = document.getElementById('autopilot-hud');
        if (state.autopilot.active && state.autopilot.target) {
            if (apHud) apHud.classList.remove('hidden');
            const dx = state.autopilot.target.pos.x - drone.pos.x;
            const dz = state.autopilot.target.pos.z - drone.pos.z;
            const range = Math.hypot(dx, dz);

            const apPhase = document.getElementById('ap-phase-badge');
            const apTarget = document.getElementById('ap-target-text');
            const apRange = document.getElementById('ap-range-text');
            const apAction = document.getElementById('ap-action-text');

            if (apPhase) apPhase.textContent = state.autopilot.phase;
            if (apTarget) apTarget.textContent = state.autopilot.target.name.toUpperCase();
            if (apRange) apRange.textContent = `${range.toFixed(1)}m`;
            if (apAction) apAction.textContent = state.autopilot.statusMsg;
        } else {
            if (apHud) apHud.classList.add('hidden');
        }

        // Timer & Score
        const m = Math.floor(state.mission.timeRemaining / 60);
        const s = Math.floor(state.mission.timeRemaining % 60);
        document.getElementById('hud-timer').textContent = `${m < 10 ? '0' + m : m}:${s < 10 ? '0' + s : s}`;
        document.getElementById('hud-score').textContent = String(state.mission.score).padStart(4, '0');

        // SVG Flight Vector Overlay Line on Radar
        const svg = document.getElementById('radar-vector-svg');
        const radR = 70; // radius of radar circle in px
        if (svg) {
            if (state.autopilot.active && state.autopilot.target) {
                const tdx = (state.autopilot.target.pos.x - drone.pos.x) * (radR / 120);
                const tdz = (state.autopilot.target.pos.z - drone.pos.z) * (radR / 120);
                const len = Math.hypot(tdx, tdz);
                const maxLen = radR - 6;
                const factor = len > maxLen ? (maxLen / len) : 1;
                const px = (70 + tdx * factor).toFixed(1);
                const py = (70 + tdz * factor).toFixed(1);
                svg.innerHTML = `
                    <line x1="70" y1="70" x2="${px}" y2="${py}" stroke="#00ff88" stroke-width="1.8" stroke-dasharray="3,3" opacity="0.9" />
                    <circle cx="${px}" cy="${py}" r="5" fill="none" stroke="#06b6d4" stroke-width="1.6" />
                `;
            } else {
                svg.innerHTML = '';
            }
        }

        // Radar Blips
        const blipsContainer = document.getElementById('radar-blips');
        if (blipsContainer) {
            blipsContainer.innerHTML = '';

            // Hospital Base blip
            const bdx = (0 - drone.pos.x) * (radR / 120);
            const bdz = (0 - drone.pos.z) * (radR / 120);
            if (bdx * bdx + bdz * bdz < radR * radR) {
                const b = document.createElement('div');
                b.className = 'radar-blip blip-base';
                b.style.left = `${70 + bdx}px`;
                b.style.top = `${70 + bdz}px`;
                b.title = 'Hospital Base Helipad [Click to Return to Base]';
                b.onclick = (e) => {
                    e.stopPropagation();
                    engageAutopilot({
                        type: 'base',
                        name: 'Hospital Base Helipad',
                        pos: new THREE.Vector3(0, 15.5, 0),
                        obj: null
                    });
                };
                if (state.autopilot.active && state.autopilot.target && state.autopilot.target.type === 'base') {
                    const lock = document.createElement('div');
                    lock.className = 'radar-target-lock';
                    lock.style.left = `${70 + bdx}px`;
                    lock.style.top = `${70 + bdz}px`;
                    blipsContainer.appendChild(lock);
                }
                blipsContainer.appendChild(b);
            }

            // Survivors (with Critical Hazard Highlighting)
            survivors.forEach(sv => {
                if (!sv.active || sv.rescued) return;
                const sdx = (sv.pos.x - drone.pos.x) * (radR / 120);
                const sdz = (sv.pos.z - drone.pos.z) * (radR / 120);
                if (sdx * sdx + sdz * sdz < radR * radR) {
                    const isCrit = (sv.triage === 'CRITICAL');
                    const b = document.createElement('div');
                    b.className = 'radar-blip ' + (isCrit ? 'blip-survivor-crit danger-pulse' : 'blip-survivor');
                    b.style.left = `${70 + sdx}px`;
                    b.style.top = `${70 + sdz}px`;
                    b.title = `${sv.name} (${sv.triage}) [Click to Auto-Rescue]`;
                    b.onclick = (e) => {
                        e.stopPropagation();
                        engageAutopilot({
                            type: 'survivor',
                            name: sv.name,
                            pos: sv.pos,
                            obj: sv
                        });
                    };
                    if (state.autopilot.active && state.autopilot.target && state.autopilot.target.obj === sv) {
                        const lock = document.createElement('div');
                        lock.className = 'radar-target-lock';
                        lock.style.left = `${70 + sdx}px`;
                        lock.style.top = `${70 + sdz}px`;
                        blipsContainer.appendChild(lock);
                    }
                    blipsContainer.appendChild(b);
                }
            });

            // Fire Hazard Zones (Highlighted with danger pulse)
            fireZones.forEach((fz, idx) => {
                if (!fz.active) return;
                const fdx = (fz.pos.x - drone.pos.x) * (radR / 120);
                const fdz = (fz.pos.z - drone.pos.z) * (radR / 120);
                if (fdx * fdx + fdz * fdz < radR * radR) {
                    const b = document.createElement('div');
                    b.className = 'radar-blip blip-fire danger-pulse';
                    b.style.left = `${70 + fdx}px`;
                    b.style.top = `${70 + fdz}px`;
                    b.title = `Hazard: Inferno Zone #${idx + 1} [Click to Auto-Suppress]`;
                    b.onclick = (e) => {
                        e.stopPropagation();
                        engageAutopilot({
                            type: 'fire',
                            name: `Inferno Zone #${idx + 1}`,
                            pos: fz.pos,
                            obj: fz
                        });
                    };
                    if (state.autopilot.active && state.autopilot.target && state.autopilot.target.obj === fz) {
                        const lock = document.createElement('div');
                        lock.className = 'radar-target-lock';
                        lock.style.left = `${70 + fdx}px`;
                        lock.style.top = `${70 + fdz}px`;
                        blipsContainer.appendChild(lock);
                    }
                    blipsContainer.appendChild(b);
                }
            });

            // Center drone pointer rotation
            const dronePtr = document.getElementById('radar-drone-pointer');
            if (dronePtr) {
                dronePtr.style.transform = `translate(-50%, -50%) rotate(${drone.yaw}deg)`;
            }
        }
    }

    // Input Handlers
    function setupInputEvents() {
        window.addEventListener('keydown', e => {
            initAudio();
            state.keys[e.code] = true;

            if (e.code === 'KeyP') {
                toggleAutopilot();
            } else if (e.code === 'KeyC') {
                state.camMode = (state.camMode + 1) % 4;
                const camNames = ['CHASE', 'FPV', 'FLIR DOWN', 'ORBIT'];
                document.getElementById('cam-mode-tag').textContent = `CAM: ${camNames[state.camMode]}`;
            } else if (e.code === 'Digit1') {
                dropPayload(1);
            } else if (e.code === 'Digit2') {
                dropPayload(2);
            } else if (e.code === 'Space') {
                e.preventDefault();
                toggleWinch();
            } else if (e.code === 'KeyL') {
                state.drone.spotlightOn = !state.drone.spotlightOn;
                spotlightLight.visible = state.drone.spotlightOn;
                const badge = document.getElementById('spotlight-badge');
                if (state.drone.spotlightOn) {
                    badge.textContent = 'SPOTLIGHT: ON [L]';
                    badge.classList.add('active');
                } else {
                    badge.textContent = 'SPOTLIGHT: OFF [L]';
                    badge.classList.remove('active');
                }
            } else if (e.code === 'KeyT') {
                state.drone.thermalMode = !state.drone.thermalMode;
                const overlay = document.getElementById('thermal-overlay');
                const badge = document.getElementById('flir-badge');
                if (state.drone.thermalMode) {
                    overlay.classList.remove('hidden');
                    badge.textContent = 'FLIR: ON [T]';
                    badge.classList.add('active');
                } else {
                    overlay.classList.add('hidden');
                    badge.textContent = 'FLIR: OFF [T]';
                    badge.classList.remove('active');
                }
            } else if (e.code === 'KeyH') {
                const modal = document.getElementById('help-modal');
                modal.classList.toggle('hidden');
            } else if (e.code === 'KeyR') {
                resetSimulator();
            } else if (e.code === 'F1') {
                e.preventDefault();
                loadMission(1);
            } else if (e.code === 'F2') {
                e.preventDefault();
                loadMission(2);
            } else if (e.code === 'F3') {
                e.preventDefault();
                loadMission(3);
            }
        });

        window.addEventListener('keyup', e => {
            state.keys[e.code] = false;
        });

        // Buttons
        document.getElementById('btn-mission-1').addEventListener('click', () => {
            setActiveMissionBtn('btn-mission-1');
            loadMission(1);
        });
        document.getElementById('btn-mission-2').addEventListener('click', () => {
            setActiveMissionBtn('btn-mission-2');
            loadMission(2);
        });
        document.getElementById('btn-mission-3').addEventListener('click', () => {
            setActiveMissionBtn('btn-mission-3');
            loadMission(3);
        });

        document.getElementById('btn-autopilot').addEventListener('click', () => toggleAutopilot());
        const quickApBtn = document.getElementById('btn-quick-autopilot');
        if (quickApBtn) {
            quickApBtn.addEventListener('click', () => engageAutopilot());
        }

        document.getElementById('btn-drop-med').addEventListener('click', () => dropPayload(1));
        document.getElementById('btn-drop-foam').addEventListener('click', () => dropPayload(2));
        document.getElementById('btn-winch').addEventListener('click', () => toggleWinch());
        document.getElementById('btn-cam').addEventListener('click', () => {
            state.camMode = (state.camMode + 1) % 4;
            const camNames = ['CHASE', 'FPV', 'FLIR DOWN', 'ORBIT'];
            document.getElementById('cam-mode-tag').textContent = `CAM: ${camNames[state.camMode]}`;
        });
        document.getElementById('btn-help').addEventListener('click', () => {
            document.getElementById('help-modal').classList.remove('hidden');
        });
        document.getElementById('btn-close-help').addEventListener('click', () => {
            document.getElementById('help-modal').classList.add('hidden');
        });
    }

    function setActiveMissionBtn(id) {
        ['btn-mission-1', 'btn-mission-2', 'btn-mission-3'].forEach(b => {
            document.getElementById(b).classList.remove('active');
        });
        document.getElementById(id).classList.add('active');
    }

    function resetSimulator() {
        state.drone.pos.set(0, 15.5, 0);
        state.drone.vel.set(0, 0, 0);
        state.drone.pitch = 0;
        state.drone.roll = 0;
        state.drone.yaw = 0;
        state.drone.throttle = 0.5;
        state.drone.battery = 100;
        state.drone.medKits = 4;
        state.drone.foamBombs = 4;
        state.drone.winchActive = false;
        state.drone.winchLength = 0;
        state.drone.rescuedSurvivorIdx = -1;
        loadMission(state.mission.current);
    }

    function onWindowResize() {
        camera.aspect = window.innerWidth / window.innerHeight;
        camera.updateProjectionMatrix();
        renderer.setSize(window.innerWidth, window.innerHeight);
    }

    // Animation Loop
    let lastTime = performance.now();
    function animate(now) {
        requestAnimationFrame(animate);
        const dt = Math.min(0.1, (now - lastTime) / 1000);
        lastTime = now;

        updatePhysics(dt);
        updateHUD();

        renderer.render(scene, camera);
    }

    // Startup
    window.addEventListener('DOMContentLoaded', () => {
        init3D();
        setupInputEvents();
        requestAnimationFrame(animate);
    });

})();
