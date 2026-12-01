/* =========================================================================
   engine.js — the maths kit and the solvers, ported from the C.
   Nothing here touches the DOM, so it can be tested on its own.
   ========================================================================= */

/* ---------------- number formatting ---------------- */

const SUP = { "0":"⁰","1":"¹","2":"²","3":"³","4":"⁴","5":"⁵","6":"⁶","7":"⁷","8":"⁸","9":"⁹","-":"⁻" };

function sup(n){
  return String(n).split("").map(c => SUP[c] || "").join("");
}

/* like printf("%.4g") */
function g4(v){
  if (v === 0) return "0";
  let s = v.toPrecision(4);
  if (s.indexOf("e") >= 0) s = Number(s).toString();
  if (s.indexOf(".") >= 0) s = s.replace(/0+$/,"").replace(/\.$/,"");
  return s;
}

/* like the C numToText(): plain for everyday values, 6.63×10⁻³⁴ for the rest */
function numToText(v){
  if (Object.is(v, -0)) v = 0;
  const a = Math.abs(v);
  if (a !== 0 && (a >= 1e5 || a < 1e-3)){
    const parts = v.toExponential(3).split("e");
    let mant = parts[0];
    if (mant.indexOf(".") >= 0) mant = mant.replace(/0+$/,"").replace(/\.$/,"");
    return mant + "×10" + sup(parseInt(parts[1], 10));
  }
  return g4(v);
}

function fmtUnit(u){ return (u && u.length) ? " " + u : ""; }

/* ---------------- solving ---------------- */

const BAD = "This symbol cannot be found from this equation.";

function die(msg){ const e = new Error(msg); e.user = msg; throw e; }
function need(v, what){ if (v === 0) die(what + " is zero, so this form cannot be used."); }

function sq(x){ return x * x; }

/* v = u + at */
function sol_vuat(x,t){
  switch(t){
    case 0: x[0] = x[1] + x[2]*x[3]; return;
    case 1: x[1] = x[0] - x[2]*x[3]; return;
    case 2: need(x[3],"the time t"); x[2] = (x[0]-x[1])/x[3]; return;
    case 3: need(x[2],"the acceleration a"); x[3] = (x[0]-x[1])/x[2]; return;
  }
  die(BAD);
}

/* s = ut + ½at² */
function sol_suat(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[3] + 0.5*x[2]*x[3]*x[3]; return;
    case 1: need(x[3],"the time t"); x[1] = (x[0] - 0.5*x[2]*x[3]*x[3])/x[3]; return;
    case 2: need(x[3],"the time t"); x[2] = 2*(x[0]-x[1]*x[3])/(x[3]*x[3]); return;
    case 3: {
      const u = x[1], a = x[2], s = x[0];
      if (a === 0){
        if (u === 0) die("With a = 0 and u = 0 the body never moves, so t has no value.");
        x[3] = s/u; return;
      }
      const disc = u*u + 2*a*s;
      if (disc < 0) die("No real time: u² + 2as is negative for these values.");
      const root = Math.sqrt(disc);
      x[3] = (-u + root)/a;
      if (x[3] < 0) x[3] = (-u - root)/a;
      if (x[3] < 0) die("Both roots are negative, so these values describe no forward motion.");
      return;
    }
  }
  die(BAD);
}

/* v² = u² + 2as */
function sol_v2u2as(x,t){
  let s;
  switch(t){
    case 0:
      s = x[1]*x[1] + 2*x[2]*x[3];
      if (s < 0) die("v² would be negative: no real final velocity for these values.");
      x[0] = Math.sqrt(s); return;
    case 1:
      s = x[0]*x[0] - 2*x[2]*x[3];
      if (s < 0) die("u² would be negative: no real initial velocity for these values.");
      x[1] = Math.sqrt(s); return;
    case 2: need(x[3],"the displacement s"); x[2] = (x[0]*x[0]-x[1]*x[1])/(2*x[3]); return;
    case 3: need(x[2],"the acceleration a"); x[3] = (x[0]*x[0]-x[1]*x[1])/(2*x[2]); return;
  }
  die(BAD);
}

/* a = (v − u)/t */
function sol_accel(x,t){
  switch(t){
    case 0: need(x[3],"the time t"); x[0] = (x[1]-x[2])/x[3]; return;
    case 1: x[1] = x[2] + x[0]*x[3]; return;
    case 2: x[2] = x[1] - x[0]*x[3]; return;
    case 3: need(x[0],"the acceleration a"); x[3] = (x[1]-x[2])/x[0]; return;
  }
  die(BAD);
}

/* p = mv */
function sol_momentum(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]; return;
    case 1: need(x[2],"the velocity v"); x[1] = x[0]/x[2]; return;
    case 2: need(x[1],"the mass m"); x[2] = x[0]/x[1]; return;
  }
  die(BAD);
}

/* F = ma */
function sol_fma(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]; return;
    case 1: need(x[2],"the acceleration a"); x[1] = x[0]/x[2]; return;
    case 2: need(x[1],"the mass m"); x[2] = x[0]/x[1]; return;
  }
  die(BAD);
}

/* J = Ft */
function sol_impulse(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]; return;
    case 1: need(x[2],"the contact time t"); x[1] = x[0]/x[2]; return;
    case 2: need(x[1],"the force F"); x[2] = x[0]/x[1]; return;
  }
  die(BAD);
}

/* F = (mv − mu)/t */
function sol_impforce(x,t){
  switch(t){
    case 0: need(x[4],"the contact time t"); x[0] = x[1]*(x[2]-x[3])/x[4]; return;
    case 1:
      if (x[2]-x[3] === 0) die("v = u, so the momentum did not change and m cannot be found.");
      x[1] = x[0]*x[4]/(x[2]-x[3]); return;
    case 2: need(x[1],"the mass m"); x[2] = x[3] + x[0]*x[4]/x[1]; return;
    case 3: need(x[1],"the mass m"); x[3] = x[2] - x[0]*x[4]/x[1]; return;
    case 4: need(x[0],"the force F"); x[4] = x[1]*(x[2]-x[3])/x[0]; return;
  }
  die(BAD);
}

/* W = mg */
function sol_weight(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]; return;
    case 1: need(x[2],"the field strength g"); x[1] = x[0]/x[2]; return;
    case 2: need(x[1],"the mass m"); x[2] = x[0]/x[1]; return;
  }
  die(BAD);
}

/* F = G m₁m₂/r² */
function sol_grav(x,t){
  switch(t){
    case 0: need(x[3],"the separation r"); x[0] = x[4]*x[1]*x[2]/(x[3]*x[3]); return;
    case 1:
      if (x[2] === 0 || x[4] === 0) die("m₂ and G must both be non-zero here.");
      x[1] = x[0]*x[3]*x[3]/(x[4]*x[2]); return;
    case 2:
      if (x[1] === 0 || x[4] === 0) die("m₁ and G must both be non-zero here.");
      x[2] = x[0]*x[3]*x[3]/(x[4]*x[1]); return;
    case 3:
      if (x[0] === 0 || x[4] === 0) die("F and G must both be non-zero here.");
      x[3] = Math.sqrt(x[4]*x[1]*x[2]/x[0]); return;
    case 4:
      if (x[1] === 0 || x[2] === 0 || x[3] === 0) die("m₁, m₂ and r must all be non-zero here.");
      x[4] = x[0]*x[3]*x[3]/(x[1]*x[2]); return;
  }
  die(BAD);
}

/* g = GM/r² */
function sol_gfield(x,t){
  switch(t){
    case 0: need(x[3],"the distance r"); x[0] = x[1]*x[2]/(x[3]*x[3]); return;
    case 1:
      if (x[2] === 0 || x[3] === 0) die("M and r must both be non-zero here.");
      x[1] = x[0]*x[3]*x[3]/x[2]; return;
    case 2:
      if (x[1] === 0 || x[3] === 0) die("G and r must both be non-zero here.");
      x[2] = x[0]*x[3]*x[3]/x[1]; return;
    case 3: need(x[0],"the field strength g"); x[3] = Math.sqrt(x[1]*x[2]/x[0]); return;
  }
  die(BAD);
}

/* T²/r³ = k */
function sol_kepler(x,t){
  switch(t){
    case 0:
      if (x[2] < 0) die("The constant k cannot be negative here.");
      x[0] = Math.sqrt(x[2]*x[1]*x[1]*x[1]); return;
    case 1:
      if (x[2] <= 0) die("The constant k must be positive to find r.");
      x[1] = Math.cbrt(x[0]*x[0]/x[2]); return;
    case 2: need(x[1],"the orbital radius r"); x[2] = x[0]*x[0]/(x[1]*x[1]*x[1]); return;
  }
  die(BAD);
}

/* v = √(GM/r) */
function sol_orbit(x,t){
  switch(t){
    case 0: need(x[3],"the orbital radius r"); x[0] = Math.sqrt(x[1]*x[2]/x[3]); return;
    case 1:
      if (x[2] === 0 || x[3] === 0) die("M and r must both be non-zero here.");
      x[1] = x[0]*x[0]*x[3]/x[2]; return;
    case 2: need(x[1],"the gravitational constant G"); x[2] = x[0]*x[0]*x[3]/x[1]; return;
    case 3: need(x[0],"the orbital speed v"); x[3] = x[1]*x[2]/(x[0]*x[0]); return;
  }
  die(BAD);
}

/* Q = mcθ */
function sol_heatmc(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]*x[3]; return;
    case 1:
      if (x[2] === 0 || x[3] === 0) die("c and θ must both be non-zero to find m.");
      x[1] = x[0]/(x[2]*x[3]); return;
    case 2:
      if (x[1] === 0 || x[3] === 0) die("m and θ must both be non-zero to find c.");
      x[2] = x[0]/(x[1]*x[3]); return;
    case 3:
      if (x[1] === 0 || x[2] === 0) die("m and c must both be non-zero to find θ.");
      x[3] = x[0]/(x[1]*x[2]); return;
  }
  die(BAD);
}

/* Q = mL */
function sol_latent(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]; return;
    case 1: need(x[2],"the specific latent heat L"); x[1] = x[0]/x[2]; return;
    case 2: need(x[1],"the mass m"); x[2] = x[0]/x[1]; return;
  }
  die(BAD);
}

/* p₁V₁/T₁ = p₂V₂/T₂ */
function sol_gasgen(x,t){
  switch(t){
    case 0:
      need(x[1],"the volume V₁"); need(x[5],"the temperature T₂"); need(x[4],"the volume V₂");
      x[0] = x[3]*x[4]*x[2]/(x[5]*x[1]); return;
    case 1:
      need(x[0],"the pressure p₁"); need(x[5],"the temperature T₂");
      x[1] = x[3]*x[4]*x[2]/(x[5]*x[0]); return;
    case 2:
      need(x[3],"the pressure p₂"); need(x[4],"the volume V₂");
      x[2] = x[0]*x[1]*x[5]/(x[3]*x[4]); return;
    case 3:
      need(x[2],"the temperature T₁"); need(x[4],"the volume V₂");
      x[3] = x[0]*x[1]*x[5]/(x[2]*x[4]); return;
    case 4:
      need(x[2],"the temperature T₁"); need(x[3],"the pressure p₂");
      x[4] = x[0]*x[1]*x[5]/(x[2]*x[3]); return;
    case 5:
      need(x[0],"the pressure p₁"); need(x[1],"the volume V₁");
      x[5] = x[3]*x[4]*x[2]/(x[0]*x[1]); return;
  }
  die(BAD);
}

/* p₁V₁ = p₂V₂ */
function sol_boyle(x,t){
  switch(t){
    case 0: need(x[1],"the volume V₁"); x[0] = x[2]*x[3]/x[1]; return;
    case 1: need(x[0],"the pressure p₁"); x[1] = x[2]*x[3]/x[0]; return;
    case 2: need(x[3],"the volume V₂"); x[2] = x[0]*x[1]/x[3]; return;
    case 3: need(x[2],"the pressure p₂"); x[3] = x[0]*x[1]/x[2]; return;
  }
  die(BAD);
}

/* V₁/T₁ = V₂/T₂ */
function sol_charles(x,t){
  switch(t){
    case 0: need(x[3],"the temperature T₂"); x[0] = x[2]*x[1]/x[3]; return;
    case 1: need(x[2],"the volume V₂"); x[1] = x[0]*x[3]/x[2]; return;
    case 2: need(x[1],"the temperature T₁"); x[2] = x[0]*x[3]/x[1]; return;
    case 3: need(x[0],"the volume V₁"); x[3] = x[2]*x[1]/x[0]; return;
  }
  die(BAD);
}

/* p₁/T₁ = p₂/T₂ */
function sol_plaw(x,t){
  switch(t){
    case 0: need(x[3],"the temperature T₂"); x[0] = x[2]*x[1]/x[3]; return;
    case 1: need(x[2],"the pressure p₂"); x[1] = x[0]*x[3]/x[2]; return;
    case 2: need(x[1],"the temperature T₁"); x[2] = x[0]*x[3]/x[1]; return;
    case 3: need(x[0],"the pressure p₁"); x[3] = x[2]*x[1]/x[0]; return;
  }
  die(BAD);
}

/* v = fλ */
function sol_wave(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]; return;
    case 1: need(x[2],"the wavelength λ"); x[1] = x[0]/x[2]; return;
    case 2: need(x[1],"the frequency f"); x[2] = x[0]/x[1]; return;
  }
  die(BAD);
}

/* T = 1/f */
function sol_period(x,t){
  if (t === 0){ need(x[1],"the frequency f"); x[0] = 1/x[1]; return; }
  if (t === 1){ need(x[0],"the period T"); x[1] = 1/x[0]; return; }
  die(BAD);
}

/* λ = ax/D */
function sol_interf(x,t){
  switch(t){
    case 0: need(x[3],"the distance D"); x[0] = x[1]*x[2]/x[3]; return;
    case 1: need(x[2],"the fringe separation x"); x[1] = x[0]*x[3]/x[2]; return;
    case 2: need(x[1],"the source separation a"); x[2] = x[0]*x[3]/x[1]; return;
    case 3: need(x[0],"the wavelength λ"); x[3] = x[1]*x[2]/x[0]; return;
  }
  die(BAD);
}

/* n = sin i / sin r, degrees */
function sol_snell(x,t){
  switch(t){
    case 0: {
      const sr = Math.sin(x[2]*Math.PI/180);
      if (Math.abs(sr) < 1e-12) die("sin r = 0, so the refractive index cannot be found.");
      const si = Math.sin(x[1]*Math.PI/180);
      x[0] = si/sr; return;
    }
    case 1: {
      const s = x[0]*Math.sin(x[2]*Math.PI/180);
      if (s > 1 || s < -1) die("n sin r is greater than 1: no real angle of incidence.");
      x[1] = Math.asin(s)*180/Math.PI; return;
    }
    case 2: {
      need(x[0],"the refractive index n");
      const s = Math.sin(x[1]*Math.PI/180)/x[0];
      if (s > 1 || s < -1) die("sin i / n is greater than 1: no real angle of refraction.");
      x[2] = Math.asin(s)*180/Math.PI; return;
    }
  }
  die(BAD);
}

/* n = real depth / apparent depth */
function sol_depth(x,t){
  switch(t){
    case 0: need(x[2],"the apparent depth"); x[0] = x[1]/x[2]; return;
    case 1: x[1] = x[0]*x[2]; return;
    case 2: need(x[0],"the refractive index n"); x[2] = x[1]/x[0]; return;
  }
  die(BAD);
}

/* n = 1/sin c */
function sol_crit(x,t){
  if (t === 0){
    const sc = Math.sin(x[1]*Math.PI/180);
    if (Math.abs(sc) < 1e-12) die("The critical angle cannot be 0° or 180°.");
    x[0] = 1/sc; return;
  }
  if (t === 1){
    need(x[0],"the refractive index n");
    if (x[0] < 1) die("n is below 1, so no total internal reflection can occur.");
    x[1] = Math.asin(1/x[0])*180/Math.PI; return;
  }
  die(BAD);
}

/* 1/f = 1/u + 1/v */
function sol_lens(x,t){
  switch(t){
    case 0:
      if (x[1]+x[2] === 0) die("u + v is zero, so f cannot be found.");
      x[0] = x[1]*x[2]/(x[1]+x[2]); return;
    case 1:
      if (x[2]-x[0] === 0) die("v = f, so the object distance cannot be found.");
      x[1] = x[0]*x[2]/(x[2]-x[0]); return;
    case 2:
      if (x[1]-x[0] === 0) die("u = f, so the image distance cannot be found.");
      x[2] = x[0]*x[1]/(x[1]-x[0]); return;
  }
  die(BAD);
}

/* m = v/u */
function sol_mag_vu(x,t){
  switch(t){
    case 0: need(x[2],"the object distance u"); x[0] = x[1]/x[2]; return;
    case 1: x[1] = x[0]*x[2]; return;
    case 2: need(x[0],"the magnification m"); x[2] = x[1]/x[0]; return;
  }
  die(BAD);
}

/* m = hᵢ/hₒ */
function sol_mag_h(x,t){
  switch(t){
    case 0: need(x[2],"the object height hₒ"); x[0] = x[1]/x[2]; return;
    case 1: x[1] = x[0]*x[2]; return;
    case 2: need(x[0],"the magnification m"); x[2] = x[1]/x[0]; return;
  }
  die(BAD);
}

/* Fₓ = F cos θ */
function sol_fx(x,t){
  switch(t){
    case 0: x[0] = x[1]*Math.cos(x[2]*Math.PI/180); return;
    case 1: {
      const c = Math.cos(x[2]*Math.PI/180);
      if (Math.abs(c) < 1e-12) die("cos θ = 0, so F cannot be found from this component.");
      x[1] = x[0]/c; return;
    }
    case 2: {
      need(x[1],"the force F");
      if (Math.abs(x[0]/x[1]) > 1) die("The component is larger than F, which is impossible.");
      x[2] = Math.acos(x[0]/x[1])*180/Math.PI; return;
    }
  }
  die(BAD);
}

/* F_y = F sin θ */
function sol_fy(x,t){
  switch(t){
    case 0: x[0] = x[1]*Math.sin(x[2]*Math.PI/180); return;
    case 1: {
      const s = Math.sin(x[2]*Math.PI/180);
      if (Math.abs(s) < 1e-12) die("sin θ = 0, so F cannot be found from this component.");
      x[1] = x[0]/s; return;
    }
    case 2: {
      need(x[1],"the force F");
      if (Math.abs(x[0]/x[1]) > 1) die("The component is larger than F, which is impossible.");
      x[2] = Math.asin(x[0]/x[1])*180/Math.PI; return;
    }
  }
  die(BAD);
}

/* F = kx */
function sol_hooke(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]; return;
    case 1: need(x[2],"the extension x"); x[1] = x[0]/x[2]; return;
    case 2: need(x[1],"the spring constant k"); x[2] = x[0]/x[1]; return;
  }
  die(BAD);
}

/* E = ½Fx */
function sol_elastic_fx(x,t){
  switch(t){
    case 0: x[0] = 0.5*x[1]*x[2]; return;
    case 1: need(x[2],"the extension x"); x[1] = 2*x[0]/x[2]; return;
    case 2: need(x[1],"the force F"); x[2] = 2*x[0]/x[1]; return;
  }
  die(BAD);
}

/* E = ½kx² */
function sol_elastic_kx(x,t){
  switch(t){
    case 0: x[0] = 0.5*x[1]*x[2]*x[2]; return;
    case 1: need(x[2],"the extension x"); x[1] = 2*x[0]/(x[2]*x[2]); return;
    case 2:
      if (x[1] <= 0) die("The spring constant k must be positive.");
      x[2] = Math.sqrt(2*x[0]/x[1]); return;
  }
  die(BAD);
}

/* P = F/A */
function sol_press(x,t){
  switch(t){
    case 0: need(x[2],"the area A"); x[0] = x[1]/x[2]; return;
    case 1: x[1] = x[0]*x[2]; return;
    case 2: need(x[0],"the pressure P"); x[2] = x[1]/x[0]; return;
  }
  die(BAD);
}

/* P = hρg */
function sol_liqpress(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]*x[3]; return;
    case 1:
      if (x[2] === 0 || x[3] === 0) die("ρ and g must both be non-zero to find the depth.");
      x[1] = x[0]/(x[2]*x[3]); return;
    case 2:
      if (x[1] === 0 || x[3] === 0) die("h and g must both be non-zero to find the density.");
      x[2] = x[0]/(x[1]*x[3]); return;
    case 3:
      if (x[1] === 0 || x[2] === 0) die("h and ρ must both be non-zero to find g.");
      x[3] = x[0]/(x[1]*x[2]); return;
  }
  die(BAD);
}

/* F₁/A₁ = F₂/A₂ */
function sol_pascal(x,t){
  switch(t){
    case 0:
      need(x[1],"the area A₁"); need(x[3],"the area A₂");
      x[0] = x[2]*x[1]/x[3]; return;
    case 1:
      need(x[3],"the area A₂"); need(x[2],"the force F₂");
      x[1] = x[0]*x[3]/x[2]; return;
    case 2: need(x[1],"the area A₁"); x[2] = x[0]*x[3]/x[1]; return;
    case 3: need(x[0],"the force F₁"); x[3] = x[2]*x[1]/x[0]; return;
  }
  die(BAD);
}

/* F_b = ρVg */
function sol_buoy(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]*x[3]; return;
    case 1:
      if (x[2] === 0 || x[3] === 0) die("V and g must both be non-zero to find the density.");
      x[1] = x[0]/(x[2]*x[3]); return;
    case 2:
      if (x[1] === 0 || x[3] === 0) die("ρ and g must both be non-zero to find the volume.");
      x[2] = x[0]/(x[1]*x[3]); return;
    case 3:
      if (x[1] === 0 || x[2] === 0) die("ρ and V must both be non-zero to find g.");
      x[3] = x[0]/(x[1]*x[2]); return;
  }
  die(BAD);
}

/* Q = It */
function sol_charge(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]; return;
    case 1: need(x[2],"the time t"); x[1] = x[0]/x[2]; return;
    case 2: need(x[1],"the current I"); x[2] = x[0]/x[1]; return;
  }
  die(BAD);
}

/* V = W/Q */
function sol_pd(x,t){
  switch(t){
    case 0: need(x[2],"the charge Q"); x[0] = x[1]/x[2]; return;
    case 1: x[1] = x[0]*x[2]; return;
    case 2: need(x[0],"the potential difference V"); x[2] = x[1]/x[0]; return;
  }
  die(BAD);
}

/* V = IR */
function sol_ohm(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]; return;
    case 1: need(x[2],"the resistance R"); x[1] = x[0]/x[2]; return;
    case 2: need(x[1],"the current I"); x[2] = x[0]/x[1]; return;
  }
  die(BAD);
}

/* R = R₁ + R₂ */
function sol_series(x,t){
  switch(t){
    case 0: x[0] = x[1]+x[2]; return;
    case 1: x[1] = x[0]-x[2]; return;
    case 2: x[2] = x[0]-x[1]; return;
  }
  die(BAD);
}

/* 1/R = 1/R₁ + 1/R₂ */
function sol_parallel(x,t){
  switch(t){
    case 0:
      if (x[1]+x[2] === 0) die("R₁ + R₂ is zero, so the combined resistance cannot be found.");
      x[0] = x[1]*x[2]/(x[1]+x[2]); return;
    case 1:
      if (x[2]-x[0] === 0) die("R equals R₂, so R₁ cannot be found from these values.");
      x[1] = x[2]*x[0]/(x[2]-x[0]); return;
    case 2:
      if (x[1]-x[0] === 0) die("R equals R₁, so R₂ cannot be found from these values.");
      x[2] = x[1]*x[0]/(x[1]-x[0]); return;
  }
  die(BAD);
}

/* ε = I(R + r) */
function sol_emf(x,t){
  switch(t){
    case 0: x[0] = x[1]*(x[2]+x[3]); return;
    case 1:
      if (x[2]+x[3] === 0) die("R + r is zero, so the current cannot be found.");
      x[1] = x[0]/(x[2]+x[3]); return;
    case 2: need(x[1],"the current I"); x[2] = x[0]/x[1]-x[3]; return;
    case 3: need(x[1],"the current I"); x[3] = x[0]/x[1]-x[2]; return;
  }
  die(BAD);
}

/* E = VIt */
function sol_energy(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]*x[3]; return;
    case 1:
      if (x[2] === 0 || x[3] === 0) die("I and t must both be non-zero to find V.");
      x[1] = x[0]/(x[2]*x[3]); return;
    case 2:
      if (x[1] === 0 || x[3] === 0) die("V and t must both be non-zero to find I.");
      x[2] = x[0]/(x[1]*x[3]); return;
    case 3:
      if (x[1] === 0 || x[2] === 0) die("V and I must both be non-zero to find t.");
      x[3] = x[0]/(x[1]*x[2]); return;
  }
  die(BAD);
}

/* P = VI */
function sol_power_vi(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]; return;
    case 1: need(x[2],"the current I"); x[1] = x[0]/x[2]; return;
    case 2: need(x[1],"the voltage V"); x[2] = x[0]/x[1]; return;
  }
  die(BAD);
}

/* P = I²R */
function sol_power_ir(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[1]*x[2]; return;
    case 1:
      if (x[2] <= 0) die("The resistance R must be positive to find the current.");
      x[1] = Math.sqrt(x[0]/x[2]); return;
    case 2: need(x[1],"the current I"); x[2] = x[0]/(x[1]*x[1]); return;
  }
  die(BAD);
}

/* P = V²/R */
function sol_power_vr(x,t){
  switch(t){
    case 0: need(x[2],"the resistance R"); x[0] = x[1]*x[1]/x[2]; return;
    case 1:
      if (x[2] <= 0) die("The resistance R must be positive to find the voltage.");
      x[1] = Math.sqrt(x[0]*x[2]); return;
    case 2: need(x[0],"the power P"); x[2] = x[1]*x[1]/x[0]; return;
  }
  die(BAD);
}

/* V₁/V₂ = N₁/N₂ */
function sol_turns(x,t){
  switch(t){
    case 0: need(x[3],"the secondary turns N₂"); x[0] = x[1]*x[2]/x[3]; return;
    case 1: need(x[2],"the primary turns N₁"); x[1] = x[0]*x[3]/x[2]; return;
    case 2: need(x[1],"the secondary voltage V₂"); x[2] = x[0]*x[3]/x[1]; return;
    case 3: need(x[0],"the primary voltage V₁"); x[3] = x[1]*x[2]/x[0]; return;
  }
  die(BAD);
}

/* V₁I₁ = V₂I₂ */
function sol_ideal(x,t){
  switch(t){
    case 0: need(x[1],"the primary current I₁"); x[0] = x[2]*x[3]/x[1]; return;
    case 1: need(x[0],"the primary voltage V₁"); x[1] = x[2]*x[3]/x[0]; return;
    case 2: need(x[3],"the secondary current I₂"); x[2] = x[0]*x[1]/x[3]; return;
    case 3: need(x[2],"the secondary voltage V₂"); x[3] = x[0]*x[1]/x[2]; return;
  }
  die(BAD);
}

/* η = (V₂I₂)/(V₁I₁) × 100% */
function sol_eff(x,t){
  switch(t){
    case 0:
      if (x[3] === 0 || x[4] === 0) die("V₁ and I₁ must both be non-zero to find the efficiency.");
      x[0] = (x[1]*x[2])/(x[3]*x[4])*100; return;
    case 1:
      if (x[2] === 0 || x[3] === 0 || x[4] === 0) die("I₂, V₁ and I₁ must all be non-zero here.");
      x[1] = (x[0]/100)*x[3]*x[4]/x[2]; return;
    case 2:
      if (x[1] === 0 || x[3] === 0 || x[4] === 0) die("V₂, V₁ and I₁ must all be non-zero here.");
      x[2] = (x[0]/100)*x[3]*x[4]/x[1]; return;
    case 3:
      if (x[4] === 0 || x[1] === 0 || x[2] === 0) die("I₁, V₂ and I₂ must all be non-zero here.");
      x[3] = x[1]*x[2]/((x[0]/100)*x[4]); return;
    case 4:
      if (x[3] === 0 || x[1] === 0 || x[2] === 0) die("V₁, V₂ and I₂ must all be non-zero here.");
      x[4] = x[1]*x[2]/((x[0]/100)*x[3]); return;
  }
  die(BAD);
}

/* E = mc² */
function sol_emc2(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]*x[2]; return;
    case 1: need(x[2],"the speed of light c"); x[1] = x[0]/(x[2]*x[2]); return;
    case 2:
      need(x[1],"the mass m");
      if (x[0]/x[1] < 0) die("Negative energy is not meaningful here.");
      x[2] = Math.sqrt(x[0]/x[1]); return;
  }
  die(BAD);
}

/* N = N₀(½)ⁿ */
function sol_decay(x,t){
  switch(t){
    case 0: x[0] = x[1]*Math.pow(0.5, x[2]); return;
    case 1: {
      const half = Math.pow(0.5, x[2]);
      if (half === 0) die("half-life power (n is too large) is zero, so this form cannot be used.");
      x[1] = x[0]/half; return;
    }
    case 2:
      if (x[0] <= 0 || x[1] <= 0) die("Both activities must be positive.");
      x[2] = Math.log(x[0]/x[1])/Math.log(0.5); return;
  }
  die(BAD);
}

/* E = hf */
function sol_photon(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]; return;
    case 1: need(x[2],"the frequency f"); x[1] = x[0]/x[2]; return;
    case 2: need(x[1],"Planck's constant h"); x[2] = x[0]/x[1]; return;
  }
  die(BAD);
}

/* E = hc/λ */
function sol_photonlam(x,t){
  switch(t){
    case 0: need(x[3],"the wavelength λ"); x[0] = x[1]*x[2]/x[3]; return;
    case 1:
      if (x[2] === 0 || x[3] === 0) die("c and λ must both be non-zero here.");
      x[1] = x[0]*x[3]/x[2]; return;
    case 2:
      if (x[1] === 0 || x[3] === 0) die("h and λ must both be non-zero here.");
      x[2] = x[0]*x[3]/x[1]; return;
    case 3: need(x[0],"the photon energy E"); x[3] = x[1]*x[2]/x[0]; return;
  }
  die(BAD);
}

/* W = hf₀ */
function sol_workfn(x,t){
  switch(t){
    case 0: x[0] = x[1]*x[2]; return;
    case 1: need(x[2],"the threshold frequency f₀"); x[1] = x[0]/x[2]; return;
    case 2: need(x[1],"Planck's constant h"); x[2] = x[0]/x[1]; return;
  }
  die(BAD);
}

/* hf = W + ½mv²max */
function sol_photo(x,t){
  switch(t){
    case 0: need(x[4],"Planck's constant h"); x[0] = (x[1] + 0.5*x[2]*x[3]*x[3])/x[4]; return;
    case 1: need(x[4],"Planck's constant h"); x[1] = x[4]*x[0] - 0.5*x[2]*x[3]*x[3]; return;
    case 2: {
      need(x[4],"Planck's constant h");
      const k = x[4]*x[0]-x[1];
      if (x[3] === 0) die("v(max) is zero, so the mass cannot be found this way.");
      x[2] = 2*k/(x[3]*x[3]); return;
    }
    case 3: {
      need(x[4],"Planck's constant h");
      const k = x[4]*x[0]-x[1];
      if (k < 0) die("No photoelectrons are emitted: hf is below the work function.");
      if (x[2] <= 0) die("The mass m must be positive.");
      x[3] = Math.sqrt(2*k/x[2]); return;
    }
    case 4: need(x[0],"the frequency f"); x[4] = (x[1] + 0.5*x[2]*x[3]*x[3])/x[0]; return;
  }
  die(BAD);
}

/* ---------------- the working ---------------- */

function varIndex(f, sym){
  for (let i = 0; i < f.vars.length; i++)
    if (f.vars[i].sym === sym) return i;
  return -1;
}

function fillTemplate(tmpl, f, x){
  return tmpl.replace(/\[([^\]]{1,12})\]/g, (whole, sym, off) => {
    const i = varIndex(f, sym);
    if (i < 0) return whole;
    const next = tmpl.charAt(off + whole.length);
    const pow = next === "²" || next === "³";
    let s = numToText(x[i]);
    if (x[i] < 0 || pow) s = "(" + s + ")";
    return s;
  });
}

function workingLines(f, target, x){
  const tmpl = (f.wk || [])[target];
  if (!tmpl) return [];
  return tmpl.split("|").map(line => fillTemplate(line, f, x)).filter(s => s.length);
}

/* run a solver on a copy of the given numbers */
function solveWith(f, target, given){
  const x = new Array(f.vars.length).fill(0);
  for (let i = 0; i < f.vars.length; i++)
    x[i] = Number(given[i]) || 0;
  try {
    f.solve(x, target);
  } catch(e){
    return { ok:false, err: e.user || "This relationship cannot be solved with these values." };
  }
  if (!isFinite(x[target]))
    return { ok:false, err:"The answer is not a finite number. Check the values you entered." };
  return { ok:true, x, value: x[target], lines: workingLines(f, target, x) };
}

function formulasInRealm(r){ return FORMULAS.filter(f => f.r === r); }
function formulasIn(r){ return FORMULAS.filter(f => f.r === r); }
