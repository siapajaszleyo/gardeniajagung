/* =========================================================================
   data-formulas-b.js — the Form 5 relationships
   ========================================================================= */

FORMULAS.push(

/* ---------- Form 5 · Chapter 1 · Force and Motion II ---------- */
{
  r:6, n:"Horizontal component of a force", e:"Fₓ = F·cos θ",
  m:"The part of a force that acts along the horizontal.",
  u:"Use when resolving a slanted force into horizontal and vertical parts.",
  c:"θ measured from the horizontal, between F and the x-axis.",
  w:"If your θ is measured from the vertical instead, sine and cosine swap. Check where θ sits on the diagram.",
  re:"F = Fₓ/cos θ      θ = cos⁻¹(Fₓ/F)",
  v:[["Fₓ","horizontal component","N"],["F","the force","N"],["θ","angle from the horizontal","°"]],
  wk:["Fₓ = F·cos θ|Fₓ = ([F])·cos([θ]°)",
      "F = Fₓ/cos θ|F = [Fₓ]/cos([θ]°)",
      "θ = cos⁻¹(Fₓ/F)|θ = cos⁻¹([Fₓ]/[F])"],
  s:sol_fx
},
{
  r:6, n:"Vertical component of a force", e:"F_y = F·sin θ",
  m:"The part of a force that acts vertically.",
  u:"Use together with the horizontal component to resolve any slanted force.",
  c:"θ measured from the horizontal, between F and the x-axis.",
  w:"The two components rebuild the original: F = √(Fₓ² + F_y²).",
  re:"F = F_y/sin θ      θ = sin⁻¹(F_y/F)",
  v:[["F_y","vertical component","N"],["F","the force","N"],["θ","angle from the horizontal","°"]],
  wk:["F_y = F·sin θ|F_y = ([F])·sin([θ]°)",
      "F = F_y/sin θ|F = [F_y]/sin([θ]°)",
      "θ = sin⁻¹(F_y/F)|θ = sin⁻¹([F_y]/[F])"],
  s:sol_fy
},
{
  r:6, n:"Hooke's law", e:"F = k·x",
  m:"The force a spring exerts is proportional to how far it is stretched or compressed.",
  u:"Use for springs, rubber bands and elastic cords within their elastic limit.",
  c:"Within the elastic limit; x is the extension from natural length, not the total length.",
  w:"If the question gives total length l, then x = l − l₀. These are the marks most often lost.",
  re:"k = F/x      x = F/k",
  v:[["F","force","N"],["k","spring constant","N m⁻¹"],["x","extension","m"]],
  wk:["F = k·x|F = ([k])([x])","k = F/x|k = [F]/([x])","x = F/k|x = [F]/([k])"],
  s:sol_hooke
},
{
  r:6, n:"Elastic potential energy (force form)", e:"E = ½·F·x",
  m:"The energy stored in a spring, from the force and the extension.",
  u:"Use when the force on the spring and its extension are both known.",
  c:"Within the elastic limit; F is the force at extension x.",
  w:"The area under the force–extension graph is ½Fx.",
  re:"F = 2E/x      x = 2E/F",
  v:[["E","elastic potential energy","J"],["F","force at that extension","N"],["x","extension","m"]],
  wk:["E = ½·F·x|E = ½([F])([x])","F = 2E/x|F = 2([E])/([x])","x = 2E/F|x = 2([E])/([F])"],
  s:sol_elastic_fx
},
{
  r:6, n:"Elastic potential energy (spring form)", e:"E = ½·k·x²",
  m:"The same stored energy, from the spring constant and the extension.",
  u:"Use when k is known — the usual form, because k is measured in the experiment.",
  c:"Within the elastic limit; x is the extension from natural length.",
  w:"Double the extension and the stored energy becomes four times larger, because it depends on x².",
  re:"k = 2E/x²      x = √(2E/k)",
  v:[["E","elastic potential energy","J"],["k","spring constant","N m⁻¹"],["x","extension","m"]],
  wk:["E = ½·k·x²|E = ½([k])[x]²",
      "k = 2E/x²|k = 2([E])/[x]²",
      "x = √(2E/k)|x = √(2([E])/([k]))"],
  s:sol_elastic_kx
},

/* ---------- Form 5 · Chapter 2 · Pressure ---------- */
{
  r:7, n:"Pressure", e:"P = F/A",
  m:"Force spread over an area — how concentrated a push is.",
  u:"Use for any normal force on a surface: a block on a table, a nail point, a shoe.",
  c:"F acts perpendicular to the area A.",
  w:"Smaller area, same force, much larger pressure — that is why a knife is sharp.",
  re:"F = P·A      A = F/P",
  v:[["P","pressure","Pa"],["F","normal force","N"],["A","area","m²"]],
  wk:["P = F/A|P = [F]/([A])","F = P·A|F = ([P])([A])","A = F/P|A = [F]/([P])"],
  s:sol_press
},
{
  r:7, n:"Pressure in a liquid column", e:"P = h·ρ·g",
  m:"The pressure a column of liquid exerts at depth h.",
  u:"Use for depth questions: dams, diving, barometers, water tanks.",
  c:"Still liquid of uniform density; h measured from the surface down to the point.",
  w:"Only depth matters, not the width or shape of the container. Total pressure adds atmospheric pressure if asked.",
  re:"h = P/(ρg)      ρ = P/(hg)      g = P/(hρ)",
  v:[["P","pressure","Pa"],["h","depth","m"],["ρ","density of the liquid","kg m⁻³"],["g","gravitational field strength","N kg⁻¹",G_EARTH]],
  wk:["P = h·ρ·g|P = ([h])([ρ])([g])",
      "h = P/(ρg)|h = [P]/(([ρ])([g]))",
      "ρ = P/(hg)|ρ = [P]/(([h])([g]))",
      "g = P/(hρ)|g = [P]/(([h])([ρ]))"],
  s:sol_liqpress
},
{
  r:7, n:"Pascal's principle", e:"F₁/A₁ = F₂/A₂",
  m:"Pressure applied to an enclosed liquid is transmitted unchanged throughout it.",
  u:"Use for hydraulic systems: car brakes, jacks, excavators.",
  c:"Enclosed, incompressible liquid; same level, or the difference is negligible.",
  w:"A small force on a small piston lifts a large load on a large piston, but the small piston must travel further.",
  re:"F₂ = F₁A₂/A₁      A₂ = F₂A₁/F₁",
  v:[["F₁","force on piston 1","N"],["A₁","area of piston 1","m²"],["F₂","force on piston 2","N"],["A₂","area of piston 2","m²"]],
  wk:["F₁/A₁ = F₂/A₂  →  F₁ = F₂A₁/A₂|F₁ = ([F₂])([A₁])/([A₂])",
      "A₁ = F₁A₂/F₂|A₁ = ([F₁])([A₂])/([F₂])",
      "F₂ = F₁A₂/A₁|F₂ = ([F₁])([A₂])/([A₁])",
      "A₂ = F₂A₁/F₁|A₂ = ([F₂])([A₁])/([F₁])"],
  s:sol_pascal
},
{
  r:7, n:"Buoyant force (Archimedes' principle)", e:"F_b = ρ·V·g",
  m:"The upward force on a body immersed in a fluid equals the weight of fluid displaced.",
  u:"Use for floating and sinking, ships, submarines, hot-air balloons.",
  c:"Body fully or partly immersed; ρ is the density of the fluid, V the displaced volume.",
  w:"Floating means the buoyant force equals the weight, not that the density is zero.",
  re:"ρ = F_b/(Vg)      V = F_b/(ρg)",
  v:[["F_b","buoyant force","N"],["ρ","density of the fluid","kg m⁻³"],["V","volume displaced","m³"],["g","gravitational field strength","N kg⁻¹",G_EARTH]],
  wk:["F_b = ρ·V·g|F_b = ([ρ])([V])([g])",
      "ρ = F_b/(Vg)|ρ = [F_b]/(([V])([g]))",
      "V = F_b/(ρg)|V = [F_b]/(([ρ])([g]))",
      "g = F_b/(ρV)|g = [F_b]/(([ρ])([V]))"],
  s:sol_buoy
},

/* ---------- Form 5 · Chapter 3 · Electricity ---------- */
{
  r:8, n:"Electric charge", e:"Q = I·t",
  m:"The charge that flows when a current runs for a time.",
  u:"Use whenever charge, current or time appear together, including electrolysis questions.",
  c:"Steady current.",
  w:"1 A = 1 C s⁻¹. One electron carries 1.6 × 10⁻¹⁹ C, so charge divided by that gives a number of electrons.",
  re:"I = Q/t      t = Q/I",
  v:[["Q","charge","C"],["I","current","A"],["t","time","s"]],
  wk:["Q = I·t|Q = ([I])([t])","I = Q/t|I = [Q]/([t])","t = Q/I|t = [Q]/([I])"],
  s:sol_charge
},
{
  r:8, n:"Potential difference", e:"V = W/Q",
  m:"The energy transferred per unit charge between two points.",
  u:"Use when energy and charge are given instead of current and resistance.",
  c:"Steady flow; W is the energy transferred by the charge Q.",
  w:"1 V = 1 J C⁻¹. This is the definition of the volt; V = IR is a consequence for a resistor.",
  re:"W = V·Q      Q = W/V",
  v:[["V","potential difference","V"],["W","energy transferred","J"],["Q","charge","C"]],
  wk:["V = W/Q|V = [W]/([Q])","W = V·Q|W = ([V])([Q])","Q = W/V|Q = [W]/([V])"],
  s:sol_pd
},
{
  r:8, n:"Ohm's law", e:"V = I·R",
  m:"For a conductor at constant temperature, voltage and current are proportional.",
  u:"Use for resistors, filament lamps at a fixed temperature, and whole circuits.",
  c:"Ohmic conductor at constant temperature.",
  w:"A filament lamp is not ohmic: its resistance rises as it heats, so its graph curves.",
  re:"I = V/R      R = V/I",
  v:[["V","potential difference","V"],["I","current","A"],["R","resistance","Ω"]],
  wk:["V = I·R|V = ([I])([R])","I = V/R|I = [V]/([R])","R = V/I|R = [V]/([I])"],
  s:sol_ohm
},
{
  r:8, n:"Resistors in series", e:"R = R₁ + R₂ + …",
  m:"Resistances in a single line add up.",
  u:"Use in series circuits, where the same current passes through every component.",
  c:"Components connected end to end, no branches.",
  w:"For more than two resistors keep adding: R = R₁ + R₂ + R₃.",
  re:"R₁ = R − R₂",
  v:[["R","total resistance","Ω"],["R₁","resistance 1","Ω"],["R₂","resistance 2","Ω"]],
  wk:["R = R₁ + R₂|R = [R₁] + [R₂]","R₁ = R − R₂|R₁ = [R] − [R₂]","R₂ = R − R₁|R₂ = [R] − [R₁]"],
  s:sol_series
},
{
  r:8, n:"Resistors in parallel", e:"1/R = 1/R₁ + 1/R₂ + …",
  m:"Resistances across the same two points combine to a smaller total.",
  u:"Use in parallel circuits, where every branch has the same voltage.",
  c:"Branches connected across the same two points.",
  w:"The total is always smaller than the smallest branch. Two equal resistors give half of one.",
  re:"R = R₁R₂/(R₁ + R₂)      R₁ = RR₂/(R₂ − R)",
  v:[["R","total resistance","Ω"],["R₁","resistance 1","Ω"],["R₂","resistance 2","Ω"]],
  wk:["1/R = 1/R₁ + 1/R₂  →  R = R₁R₂/(R₁ + R₂)|R = ([R₁])([R₂])/([R₁] + [R₂])",
      "R₁ = R·R₂/(R₂ − R)|R₁ = ([R])([R₂])/([R₂] − [R])",
      "R₂ = R·R₁/(R₁ − R)|R₂ = ([R])([R₁])/([R₁] − [R])"],
  s:sol_parallel
},
{
  r:8, n:"Electromotive force", e:"ε = I·R + I·r = V + I·r",
  m:"The energy per charge supplied by a source, part of it lost inside the source itself.",
  u:"Use when a battery has internal resistance: terminal voltage, current, or the lost volts.",
  c:"Single source of emf ε with internal resistance r driving current I through external R.",
  w:"Terminal voltage V = ε − Ir is always less than ε while current flows. 'Lost volts' = Ir.",
  re:"I = ε/(R + r)      R = ε/I − r      r = ε/I − R",
  v:[["ε","electromotive force","V"],["I","current","A"],["R","external resistance","Ω"],["r","internal resistance","Ω"]],
  wk:["ε = I(R + r)|ε = ([I])([R] + [r])",
      "I = ε/(R + r)|I = [ε]/([R] + [r])",
      "R = ε/I − r|R = [ε]/([I]) − [r]",
      "r = ε/I − R|r = [ε]/([I]) − [R]"],
  s:sol_emf
},
{
  r:8, n:"Electrical energy", e:"E = V·I·t",
  m:"The energy used by a component carrying a current for a time.",
  u:"Use for electricity bills, heaters, and energy-transfer questions.",
  c:"Steady current and voltage over the time t.",
  w:"In joules this is E = VIt. To bill in kWh, divide by 3.6 × 10⁶.",
  re:"V = E/(It)      I = E/(Vt)      t = E/(VI)",
  v:[["E","electrical energy","J"],["V","potential difference","V"],["I","current","A"],["t","time","s"]],
  wk:["E = V·I·t|E = ([V])([I])([t])",
      "V = E/(I·t)|V = [E]/(([I])([t]))",
      "I = E/(V·t)|I = [E]/(([V])([t]))",
      "t = E/(V·I)|t = [E]/(([V])([I]))"],
  s:sol_energy
},
{
  r:8, n:"Electrical power (voltage and current)", e:"P = V·I",
  m:"The rate at which a component transfers energy, from its voltage and current.",
  u:"Use when voltmeter and ammeter readings are both available.",
  c:"Steady voltage and current; V and I measured across and through the same component.",
  w:"This is the first form of the listed line P = VI = I²R = V²/R.",
  re:"V = P/I      I = P/V",
  v:[["P","power","W"],["V","potential difference","V"],["I","current","A"]],
  wk:["P = V·I|P = ([V])([I])","V = P/I|V = [P]/([I])","I = P/V|I = [P]/([V])"],
  s:sol_power_vi
},
{
  r:8, n:"Electrical power (current and resistance)", e:"P = I²·R",
  m:"Power from the current through a resistor and its resistance.",
  u:"Use when the current is known but the voltage is not — a common SPM shortcut.",
  c:"Ohmic component; I is the current through R.",
  w:"Because I is squared, doubling the current quadruples the power.",
  re:"I = √(P/R)      R = P/I²",
  v:[["P","power","W"],["I","current","A"],["R","resistance","Ω"]],
  wk:["P = I²·R|P = [I]²([R])","I = √(P/R)|I = √([P]/([R]))","R = P/I²|R = [P]/[I]²"],
  s:sol_power_ir
},
{
  r:8, n:"Electrical power (voltage and resistance)", e:"P = V²/R",
  m:"Power from the voltage across a resistor and its resistance.",
  u:"Use when the supply voltage and the resistance are known, as in a heater element.",
  c:"Ohmic component; V is the voltage across R.",
  w:"Higher resistance at the same voltage means less power.",
  re:"V = √(P·R)      R = V²/P",
  v:[["P","power","W"],["V","potential difference","V"],["R","resistance","Ω"]],
  wk:["P = V²/R|P = [V]²/([R])","V = √(P·R)|V = √(([P])([R]))","R = V²/P|R = [V]²/([P])"],
  s:sol_power_vr
},

/* ---------- Form 5 · Chapter 4 · Electromagnetism ---------- */
{
  r:9, n:"Transformer turns ratio", e:"V₁/V₂ = N₁/N₂",
  m:"The voltage ratio of a transformer equals the ratio of its turns.",
  u:"Use for step-up and step-down transformer questions.",
  c:"Ideal transformer: no flux loss, no resistance in the coils.",
  w:"A step-up transformer raises voltage but lowers current — power is not created.",
  re:"V₂ = V₁N₂/N₁      N₂ = N₁V₂/V₁",
  v:[["V₁","primary voltage","V"],["V₂","secondary voltage","V"],["N₁","primary turns",""],["N₂","secondary turns",""]],
  wk:["V₁/V₂ = N₁/N₂  →  V₁ = V₂N₁/N₂|V₁ = ([V₂])([N₁])/([N₂])",
      "V₂ = V₁N₂/N₁|V₂ = ([V₁])([N₂])/([N₁])",
      "N₁ = V₁N₂/V₂|N₁ = ([V₁])([N₂])/([V₂])",
      "N₂ = V₂N₁/V₁|N₂ = ([V₂])([N₁])/([V₁])"],
  s:sol_turns
},
{
  r:9, n:"Ideal transformer (power)", e:"V₁·I₁ = V₂·I₂",
  m:"In an ideal transformer the power in equals the power out.",
  u:"Use to find the current on one side when the other side's V and I are known.",
  c:"Ideal transformer, 100% efficiency.",
  w:"With a real transformer use the efficiency equation instead; the output power is smaller.",
  re:"I₂ = V₁I₁/V₂      V₂ = V₁I₁/I₂",
  v:[["V₁","primary voltage","V"],["I₁","primary current","A"],["V₂","secondary voltage","V"],["I₂","secondary current","A"]],
  wk:["V₁·I₁ = V₂·I₂  →  V₁ = V₂I₂/I₁|V₁ = ([V₂])([I₂])/([I₁])",
      "I₁ = V₂I₂/V₁|I₁ = ([V₂])([I₂])/([V₁])",
      "V₂ = V₁I₁/I₂|V₂ = ([V₁])([I₁])/([I₂])",
      "I₂ = V₁I₁/V₂|I₂ = ([V₁])([I₁])/([V₂])"],
  s:sol_ideal
},
{
  r:9, n:"Transformer efficiency", e:"η = (V₂I₂)/(V₁I₁) × 100%",
  m:"The percentage of input power that leaves as useful output power.",
  u:"Use when a transformer is not ideal and heat losses are present.",
  c:"Input and output measured at the same moment, same units.",
  w:"Efficiency is always below 100%. Losses come from resistance in the coils, eddy currents and hysteresis.",
  re:"output power = η × input power / 100",
  v:[["η","efficiency","%"],["V₂","secondary voltage","V"],["I₂","secondary current","A"],
     ["V₁","primary voltage","V"],["I₁","primary current","A"]],
  wk:["η = (V₂I₂)/(V₁I₁) × 100%|η = ([V₂])([I₂])/(([V₁])([I₁])) × 100",
      "V₂ = ηV₁I₁/(100·I₂)|V₂ = ([η])([V₁])([I₁])/(100([I₂]))",
      "I₂ = ηV₁I₁/(100·V₂)|I₂ = ([η])([V₁])([I₁])/(100([V₂]))",
      "V₁ = 100·V₂I₂/(η·I₁)|V₁ = 100([V₂])([I₂])/(([η])([I₁]))",
      "I₁ = 100·V₂I₂/(η·V₁)|I₁ = 100([V₂])([I₂])/(([η])([V₁]))"],
  s:sol_eff
},

/* ---------- Form 5 · Chapter 6 · Nuclear Physics ---------- */
{
  r:11, n:"Mass–energy equivalence", e:"E = m·c²",
  m:"A mass m is equivalent to an enormous amount of energy.",
  u:"Use for nuclear fission, fusion, and the mass defect of a nucleus.",
  c:"c = 3.00 × 10⁸ m s⁻¹; the mass is the defect, not the whole nucleus.",
  w:"Answers come out in joules. Divide by 1.6 × 10⁻¹³ to convert to MeV.",
  re:"m = E/c²      c = √(E/m)",
  v:[["E","energy released","J"],["m","mass defect","kg"],["c","speed of light","m s⁻¹",C_LIGHT]],
  wk:["E = m·c²|E = ([m])[c]²","m = E/c²|m = [E]/[c]²","c = √(E/m)|c = √([E]/[m])"],
  s:sol_emc2
},
{
  r:11, n:"Radioactive decay (half-life)", e:"N = N₀·(½)ⁿ",
  m:"How much of a sample remains after n half-lives have passed.",
  u:"Use for activity, count rate, or number of undecayed nuclei after a time.",
  c:"n is the number of half-lives; the decay is random but the pattern is statistical.",
  w:"Find n from n = t/T½ first. After one half-life half remains, after two a quarter.",
  re:"N₀ = N/(½)ⁿ      n = ln(N/N₀)/ln(½)      n = t/T½",
  v:[["N","number remaining","counts s⁻¹ or nuclei"],["N₀","initial number","counts s⁻¹ or nuclei"],["n","number of half-lives",""]],
  wk:["N = N₀(½)ⁿ|N = ([N₀])(½)^[n]",
      "N₀ = N/(½)ⁿ|N₀ = [N]/(½)^[n]",
      "n = ln(N/N₀)/ln(½)|n = ln([N]/[N₀])/ln(½)"],
  s:sol_decay
},

/* ---------- Form 5 · Chapter 7 · Quantum Physics ---------- */
{
  r:12, n:"Photon energy", e:"E = h·f",
  m:"The energy carried by one photon of light of frequency f.",
  u:"Use whenever light is treated as particles: photoelectric effect, emission spectra.",
  c:"h = 6.63 × 10⁻³⁴ J s; f in hertz.",
  w:"Photon energy depends on frequency, not on brightness. Brighter light means more photons, not more energetic ones.",
  re:"f = E/h      h = E/f",
  v:[["E","photon energy","J"],["h","Planck's constant","J s",H_PLANCK],["f","frequency","Hz"]],
  wk:["E = h·f|E = ([h])([f])","h = E/f|h = [E]/([f])","f = E/h|f = [E]/([h])"],
  s:sol_photon
},
{
  r:12, n:"Photon energy (wavelength form)", e:"E = h·c/λ",
  m:"The same photon energy, written with wavelength instead of frequency.",
  u:"Use when a wavelength is given — the usual form in SPM photoelectric questions.",
  c:"Light in vacuum or air; λ in metres.",
  w:"Convert nm to m first: 500 nm = 5.00 × 10⁻⁷ m.",
  re:"λ = hc/E      h = Eλ/c",
  v:[["E","photon energy","J"],["h","Planck's constant","J s",H_PLANCK],["c","speed of light","m s⁻¹",C_LIGHT],["λ","wavelength","m"]],
  wk:["E = h·c/λ|E = ([h])([c])/([λ])",
      "h = E·λ/c|h = ([E])([λ])/([c])",
      "c = E·λ/h|c = ([E])([λ])/([h])",
      "λ = h·c/E|λ = ([h])([c])/([E])"],
  s:sol_photonlam
},
{
  r:12, n:"Work function", e:"W = h·f₀",
  m:"The minimum energy needed to release an electron from a metal surface.",
  u:"Use to find the threshold frequency of a metal, or the work function from it.",
  c:"Clean metal surface; f₀ is the lowest frequency that emits electrons.",
  w:"Below f₀ no electrons leave at all, however bright the light.",
  re:"f₀ = W/h      h = W/f₀",
  v:[["W","work function","J"],["h","Planck's constant","J s",H_PLANCK],["f₀","threshold frequency","Hz"]],
  wk:["W = h·f₀|W = ([h])([f₀])","h = W/f₀|h = [W]/([f₀])","f₀ = W/h|f₀ = [W]/([h])"],
  s:sol_workfn
},
{
  r:12, n:"Einstein's photoelectric equation", e:"h·f = W + ½·m·v²max",
  m:"Photon energy splits into escaping the metal and the kinetic energy of the electron.",
  u:"Use to find the maximum speed of photoelectrons, the work function, or the threshold frequency.",
  c:"Single photon absorbed by a single electron; v(max) is the fastest electron.",
  w:"hf must exceed W, otherwise nothing is emitted. The ½mv² term is the maximum kinetic energy.",
  re:"K(max) = hf − W      v(max) = √(2(hf − W)/m)",
  v:[["f","frequency of the light","Hz"],["W","work function","J"],["m","mass of an electron","kg"],
     ["v","maximum speed of the electron","m s⁻¹"],["h","Planck's constant","J s",H_PLANCK]],
  wk:["f = (W + ½mv²max)/h|f = ([W] + ½([m])[v]²)/([h])",
      "W = hf − ½mv²max|W = ([h])([f]) − ½([m])[v]²",
      "m = 2(hf − W)/v²max|m = 2(([h])([f]) − [W])/[v]²",
      "v(max) = √(2(hf − W)/m)|v = √(2(([h])([f]) − [W])/[m])",
      "h = (W + ½mv²max)/f|h = ([W] + ½([m])[v]²)/([f])"],
  s:sol_photo
}

);

/* normalise the short-hand variable tuples into objects */
FORMULAS.forEach((f, i) => {
  f.id = "f" + i;
  f.solve = f.s;
  f.vars = f.v.map(t => ({ sym:t[0], name:t[1], unit:t[2] || "", def:t[3], isConst:t.length > 3 }));
});
