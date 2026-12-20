(() => {
  const $=id=>document.getElementById(id),canvas=$("radarCanvas");let latest=null;
  function setConnection(state){const node=$("connectionPill");node.classList.toggle("offline",state==="offline");node.classList.toggle("stale",state==="stale");node.innerHTML='<span class="live-dot"></span><span>'+(state==="offline"?"HUB OFFLINE":state==="stale"?"FEED STALE":"HUB CONNECTED")+'</span>';}
  function render(state){latest=state;setConnection(state.feed_stale?"stale":"online");$("hudFeedState").textContent=state.feed_stale?"STALE":"SIM";$("feedAgeValue").textContent="FEED "+state.feed_age_ms+" MS";$("trackingStatus").textContent=state.tracking&&state.tracking.active?"TRACKING "+state.tracking.contact.toUpperCase()+" · DEMO":"NO CONTACT TRACKED";const alert=(state.alerts||[])[0],banner=$("alertBanner");if(alert){banner.classList.remove("hidden");$("alertTitle").textContent=alert.title;$("alertInstruction").textContent=alert.instruction;}else{banner.classList.add("hidden");}window.AirballRadar.drawRadar(canvas,state,performance.now());}
  async function refresh(){try{const response=await fetch("/api/state",{cache:"no-store"});if(!response.ok)throw new Error("Hub unavailable");render(await response.json());}catch(_){setConnection("offline");$("hudFeedState").textContent="OFF";$("trackingStatus").textContent="NO SIMULATOR CONNECTION";}}
  refresh();setInterval(refresh,250);
  function drawLoop(){if(latest)window.AirballRadar.drawRadar(canvas,latest,performance.now());requestAnimationFrame(drawLoop);}requestAnimationFrame(drawLoop);
  window.addEventListener("resize",()=>{if(latest)window.AirballRadar.drawRadar(canvas,latest,performance.now());});
})();
