/* =========================================================================
   data-notes.js — one card per chapter: the facts that get marked, and
   the three mistakes that cost the most.
   ========================================================================= */

const NOTES = [

/* 0 · Form 4 · Chapter 1 · Measurement */
{
  headline:"A measurement is a number, a unit, and an admission of doubt.",
  points:[
    "Base quantities: length (m), mass (kg), time (s), temperature (K), current (A). Every other quantity is built from these.",
    "Derived units follow the algebra: speed m s⁻¹, force kg m s⁻² = N, pressure N m⁻² = Pa, work N m = J.",
    "Read a ruler or vernier to the smallest division, then add one estimated digit. That extra digit is what 'precision' means.",
    "Accuracy is closeness to the true value. Precision is closeness of repeated readings to each other. They are not the same thing.",
    "A zero error shifts every reading by the same amount. Check the vernier or micrometer against its closed jaws before you trust it.",
    "On a graph, the gradient is Δy/Δx taken over the widest triangle you can draw, and the intercept is read where the line crosses the axis.",
    "Uncertainty of a single reading is half the smallest division; for repeated readings use half the range."
  ],
  traps:[
    "Do not tidy 2.50 into 2.5. The trailing zero is a real digit and it carries the precision.",
    "Random error scatters above and below and averages out; systematic error pulls every reading the same way and does not.",
    "When the question says 'suitable instrument', name it and give its precision — a metre rule to 0.1 cm, a vernier to 0.01 cm."
  ]
},

/* 1 · Form 4 · Chapter 2 · Force and Motion I */
{
  headline:"Motion is three graphs and three equations, and they say the same thing.",
  points:[
    "Distance and speed are scalars. Displacement and velocity carry direction, and the sign is part of the answer.",
    "For constant acceleration only: v = u + at, s = ut + ½at², v² = u² + 2as.",
    "The gradient of a velocity–time graph is acceleration; the area under it is displacement.",
    "Newton's second law uses the resultant force: F = ma. Draw the arrows before you write the equation.",
    "Momentum p = mv. Impulse Ft = mv − mu, and it equals the change in momentum, not the momentum itself.",
    "Free fall is constant acceleration g = 9.81 m s⁻² downwards, with air resistance ignored.",
    "Weight is a force, W = mg; mass is not."
  ],
  traps:[
    "A ball thrown up slows at g and speeds up coming down at g. If up is positive, a = −g for the whole flight — choose once and keep it.",
    "s = ut + ½at² measures from where the body was at t = 0. If it started earlier, your s is not the total distance.",
    "Deceleration is a negative acceleration, not a negative speed."
  ]
},

/* 2 · Form 4 · Chapter 3 · Gravitation */
{
  headline:"Gravity is an inverse-square conversation between two masses.",
  points:[
    "F = Gm₁m₂/r², with G = 6.67×10⁻¹¹ N m² kg⁻² and r measured from centre to centre.",
    "Doubling r divides the force by four. Tripling r divides it by nine.",
    "Field strength at a distance: g = GM/r². It weakens with height, which is why satellites far out move slowly.",
    "Kepler's third law: T² is proportional to a³, so T²/a³ is the same for every planet around one star.",
    "A satellite stays up when its orbital speed supplies exactly the centripetal force: v = √(GM/(R + h)).",
    "Geostationary means a 24-hour period, above the equator, moving with the Earth — three conditions, all needed.",
    "Escape velocity v = √(2GM/R) is the speed at which kinetic energy equals the depth of the gravitational well."
  ],
  traps:[
    "r is never the height above the surface — add the planet's radius.",
    "G and g are different letters and different things; do not substitute one for the other.",
    "Keep masses in kg and distances in m; a km left unconverted is the most common lost mark in this chapter."
  ]
},

/* 3 · Form 4 · Chapter 4 · Heat */
{
  headline:"Heat is energy in transit; temperature is the average kinetic energy it leaves behind.",
  points:[
    "Two bodies in thermal equilibrium have equal temperature and zero net heat flow. Heat still crosses both ways — equally.",
    "Q = mcθ raises the temperature of a mass. Q = mL changes its state at constant temperature.",
    "Specific heat capacity is per kilogram: the energy to lift 1 kg by 1 °C. Heat capacity is for the whole object.",
    "Boyle: P₁V₁ = P₂V₂ at constant temperature. Charles: V₁/T₁ = V₂/T₂ at constant pressure. Pressure law: P₁/T₁ = P₂/T₂ at constant volume.",
    "All three gas laws need kelvin. T(K) = θ(°C) + 273.",
    "Heat lost by the hot body equals heat gained by the cold one, only when the container is insulated and nothing escapes.",
    "A mercury thermometer is read against two fixed points: 0 °C at ice, 100 °C at steam. Interpolate between them."
  ],
  traps:[
    "Never put θ into Q = mL. During a change of state the temperature does not move.",
    "A large mass at a low temperature can hold more energy than a small mass that is hotter.",
    "For a gas law question, write the kelvin values down first, before any algebra."
  ]
},

/* 4 · Form 4 · Chapter 5 · Waves */
{
  headline:"A wave carries energy and information, never matter.",
  points:[
    "v = fλ, and f = 1/T. Frequency is set by the source; it does not change when the wave enters a new medium.",
    "Transverse: vibration across the direction of travel. Longitudinal: vibration along it, in compressions and rarefactions.",
    "Amplitude is the maximum displacement from rest; wavelength is the distance between two points in phase.",
    "Refraction happens because the speed changes. Since f is fixed, λ must change with it.",
    "Diffraction is most obvious when the gap is about the same size as the wavelength, or smaller.",
    "Interference needs two coherent sources: same frequency, constant phase difference.",
    "Damping removes energy, so amplitude falls while the period stays almost the same. Resonance is driving at the natural frequency."
  ],
  traps:[
    "Do not say the frequency changes when a wave slows down. It does not — the wavelength does.",
    "Amplitude never affects speed or frequency.",
    "Two sources are not coherent just because they are loud; they must share a frequency and a fixed phase relationship."
  ]
},

/* 5 · Form 4 · Chapter 6 · Light and Optics */
{
  headline:"Light bends because it slows, and lenses are just careful bends.",
  points:[
    "Refractive index n = sin i / sin r = c/v = real depth / apparent depth.",
    "Total internal reflection needs two things at once: light going from denser to less dense, and the angle of incidence above the critical angle c, where sin c = 1/n.",
    "Thin lens: 1/f = 1/u + 1/v. Magnification m = v/u = hᵢ/hₒ.",
    "Power P = 1/f with f in metres. Convex is positive, concave is negative.",
    "Signs: real image distances positive, virtual negative; convex focal length positive, concave negative.",
    "A concave lens always gives a virtual, upright, diminished image. A convex lens depends on where the object stands.",
    "Draw two rays: parallel-then-through-focus, and through-centre-undeviated. Where they meet is the image."
  ],
  traps:[
    "n is always greater than 1; an answer below 1 means the fraction was upside down.",
    "A negative image distance is not an error — it means the image is virtual and on the same side as the object.",
    "Convert centimetres to metres before P = 1/f, or your dioptre will be out by a hundred."
  ]
},

/* 6 · Form 5 · Chapter 1 · Force and Motion II */
{
  headline:"Forces are arrows: add them head to tail, or split them into parts.",
  points:[
    "Resolve before you add: Fx = F cos θ, Fy = F sin θ, with θ measured from the horizontal.",
    "Equilibrium means the resultant is zero — the force triangle closes.",
    "Friction opposes relative motion, not motion itself. At the point of slipping, F = μN.",
    "Work W = Fs cos θ. It is zero when the force is perpendicular to the displacement.",
    "Energy: kinetic ½mv², gravitational mgh, elastic ½kx² or ½Fx.",
    "Power P = W/t, and for a body moving at constant speed P = Fv.",
    "Momentum is conserved when no external force acts. Kinetic energy is conserved only in an elastic collision."
  ],
  traps:[
    "Hooke's law F = kx needs x in metres; a spring constant in N m⁻¹ is meaningless against centimetres.",
    "Momentum is a vector: a body reversing direction changes sign, not just speed.",
    "In an inelastic collision momentum survives but kinetic energy does not — do not set them equal."
  ]
},

/* 7 · Form 5 · Chapter 2 · Pressure */
{
  headline:"Pressure is force spread thin, and in a liquid it grows with depth.",
  points:[
    "P = F/A in pascals. One pascal is one newton per square metre.",
    "In a liquid P = hρg: depth, density and gravity, and nothing else. The shape of the container does not matter.",
    "Atmospheric pressure is about 1.0×10⁵ Pa, which holds up 76 cm of mercury or about 10 m of water.",
    "Pascal's principle: pressure applied to a trapped liquid is transmitted undiminished, so F₁/A₁ = F₂/A₂ in a hydraulic press.",
    "Archimedes: the upthrust equals the weight of fluid displaced, so a floating body displaces its own weight.",
    "Bernoulli: where a fluid moves faster, its pressure is lower."
  ],
  traps:[
    "h is vertical depth below the surface, not the length of a slanted tube.",
    "A wider tank does not give greater pressure at the same depth.",
    "Water is 1000 kg m⁻³, not 1 g cm⁻³, when you work in SI."
  ]
},

/* 8 · Form 5 · Chapter 3 · Electricity */
{
  headline:"Charge is conserved, energy per charge is what we call voltage, and resistance is the toll.",
  points:[
    "I = Q/t, so Q = It. One electron carries 1.6×10⁻¹⁹ C.",
    "Voltage is energy per charge: V = W/Q. EMF is the energy given per coulomb by the source; potential difference is the energy taken per coulomb by a component.",
    "Ohm's law V = IR holds for a conductor at constant temperature. A filament lamp is not ohmic.",
    "Series: one path, same current, voltages add, resistances add.",
    "Parallel: same voltage, currents add, and 1/R adds.",
    "Power P = VI = I²R = V²/R. Energy E = Pt, and household bills use the kilowatt-hour.",
    "Resistance of a wire R = ρl/A: longer is worse, thicker is better."
  ],
  traps:[
    "Current is not used up as it goes round. It is the same before and after every component in series.",
    "An ammeter goes in series with low resistance; a voltmeter goes in parallel with high resistance.",
    "kWh measures energy, kW measures power. A 1 kW heater for 2 hours is 2 kWh, not 2 kW."
  ]
},

/* 9 · Form 5 · Chapter 4 · Electromagnetism */
{
  headline:"A current makes a magnetic field, and a changing field makes a current.",
  points:[
    "Right-hand grip rule: thumb along the current, fingers curl the way the field goes.",
    "A current-carrying wire in a field feels F = BIl sin θ; the force is greatest when the wire is perpendicular to the field and zero when it is parallel.",
    "A moving charge feels F = Bqv. Its path curves into a circle because the force is always perpendicular to the velocity.",
    "Fleming's left hand gives the motor effect; the right hand gives the generator effect.",
    "Faraday: the induced EMF is proportional to the rate of change of magnetic flux. Lenz: the induced current opposes the change that made it.",
    "Transformer: Vₛ/Vₚ = Nₛ/Nₚ. For an ideal transformer VₚIₚ = VₛIₛ, so stepping voltage up steps current down."
  ],
  traps:[
    "Lenz's law is conservation of energy wearing a disguise — say that in the explanation, not just 'it opposes'.",
    "A transformer needs a changing flux, so it works only with alternating current.",
    "sin θ uses the angle between the wire and the field, not with the normal."
  ]
},

/* 10 · Form 5 · Chapter 5 · Electronics */
{
  headline:"No formula is prescribed here: this chapter is marked on description and reasoning.",
  points:[
    "Thermionic emission: a heated metal surface releases electrons. Rate rises with temperature, surface area and the choice of metal.",
    "An electron gun accelerates those electrons with a high voltage; they then travel in a beam.",
    "In a cathode-ray oscilloscope the Y-plates move the trace up and down, the time-base sweeps it across, and the Y-gain sets the scale.",
    "A diode conducts when forward biased and blocks when reverse biased, which is what makes rectification possible.",
    "Half-wave rectification uses one diode; full-wave uses a bridge of four.",
    "A transistor works as a switch: a small base current controls a much larger collector current.",
    "Logic gates: NOT inverts, AND needs both, OR needs either, NAND and NOR are their negations."
  ],
  traps:[
    "Say 'forward biased' explicitly when you explain conduction; the mark is for the direction, not the word 'conducts'.",
    "On a CRO, the time-base controls horizontal speed and the Y-gain controls vertical size. Do not mix them up.",
    "When a question asks for a truth table, fill every row — a partial table scores partial marks only."
  ]
},

/* 11 · Form 5 · Chapter 6 · Nuclear Physics */
{
  headline:"Unstable nuclei settle down at random, and the missing mass becomes energy.",
  points:[
    "Nucleon number A = protons + neutrons; proton number Z = protons. Isotopes share Z and differ in A.",
    "Alpha is a helium nucleus: A falls by 4, Z falls by 2. Beta is an electron: A unchanged, Z rises by 1. Gamma changes neither.",
    "Half-life is the time for half the undecayed nuclei to decay. After n half-lives, N = N₀ (½)ⁿ.",
    "The count rate follows the same halving rule, which is how archaeology dates wood from its carbon-14 activity.",
    "Mass defect is the mass that disappears in a reaction; E = mc² turns it into energy.",
    "1 u = 1.66×10⁻²⁷ kg, so an atomic mass in u becomes kilograms by multiplying.",
    "Fission splits a heavy nucleus and releases neutrons; fusion joins light ones and needs enormous temperature."
  ],
  traps:[
    "Half-life does not halve the mass you can see — it halves the number of undecayed nuclei.",
    "Mass defect is before minus after, not the mass of the uranium.",
    "In a decay equation the nucleon numbers and the proton numbers must balance on both sides separately."
  ]
},

/* 12 · Form 5 · Chapter 7 · Quantum Physics */
{
  headline:"Light arrives in packets, and one electron can only take one packet.",
  points:[
    "A photon carries E = hf = hc/λ, with h = 6.63×10⁻³⁴ J s. Its momentum is p = h/λ.",
    "De Broglie: any particle with momentum has a wavelength λ = h/mv, which is why a cricket ball's wave is undetectable.",
    "A beam of n photons per second carries power P = nhf.",
    "The photoelectric effect happens only above a threshold frequency f₀, however bright the light.",
    "Work function W = hf₀ is the minimum energy to free an electron; the rest becomes kinetic energy: hf = W + K(max).",
    "Brightness sets the number of photons, so it sets the current. Frequency sets each photon's energy, so it sets K(max).",
    "Graph of K(max) against f: gradient h, intercept −W, and the threshold frequency where it crosses the axis."
  ],
  traps:[
    "Bright red light never ejects electrons from a metal whose threshold is in the ultraviolet, no matter how intense it is.",
    "K(max) does not change when intensity changes — only the number of electrons, and therefore the current, changes.",
    "Convert nanometres to metres before dividing by λ, or hc/λ will be out by a factor of a billion."
  ]
}

];
