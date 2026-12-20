(() => {
  const C = {grid:"#294158",gridSoft:"#1a3044",text:"#a9bdcf",wearer:"#63b5f5",drone:"#f28a32",contact:"#aa9aea",vehicle:"#e3bb62",animal:"#77c78a",other:"#8aa2b8",alert:"#ff806b"};
  function rgba(hex, alpha) {
    const value = hex.replace("#", "");
    const r = parseInt(value.slice(0,2),16), g = parseInt(value.slice(2,4),16), b = parseInt(value.slice(4,6),16);
    return "rgba(" + r + "," + g + "," + b + "," + alpha + ")";
  }
  function drawRadar(canvas, state, timestamp) {
    if (!canvas || !state) return;
    const rect=canvas.getBoundingClientRect(), width=Math.max(160,rect.width), height=Math.max(160,rect.height);
    const dpr=Math.min(window.devicePixelRatio||1,2), pw=Math.round(width*dpr), ph=Math.round(height*dpr);
    if(canvas.width!==pw||canvas.height!==ph){canvas.width=pw;canvas.height=ph;}
    const ctx=canvas.getContext("2d");ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,width,height);
    const size=Math.min(width,height),cx=width/2,cy=height/2,radius=size*.435,maxRange=32,scale=radius/maxRange;
    const point=(x,y)=>({x:cx+x*scale,y:cy-y*scale});
    ctx.save();
    ctx.strokeStyle=C.gridSoft;ctx.lineWidth=1;
    for(let i=-4;i<=4;i++){const p=i*radius/4;ctx.beginPath();ctx.moveTo(cx+p,cy-radius);ctx.lineTo(cx+p,cy+radius);ctx.stroke();ctx.beginPath();ctx.moveTo(cx-radius,cy+p);ctx.lineTo(cx+radius,cy+p);ctx.stroke();}
    for(const meters of [8,16,24,32]){ctx.beginPath();ctx.arc(cx,cy,meters*scale,0,Math.PI*2);ctx.strokeStyle=C.grid;ctx.setLineDash([3,5]);ctx.stroke();ctx.setLineDash([]);ctx.fillStyle="#7790a6";ctx.font="9px Consolas,monospace";ctx.fillText(meters+"m",cx+5,cy-meters*scale+11);}
    ctx.setLineDash([4,5]);ctx.strokeStyle="#4b657d";ctx.beginPath();ctx.moveTo(cx-radius,cy);ctx.lineTo(cx+radius,cy);ctx.stroke();ctx.beginPath();ctx.moveTo(cx,cy-radius);ctx.lineTo(cx,cy+radius);ctx.stroke();ctx.setLineDash([]);
    ctx.fillStyle=C.text;ctx.font="bold 9px Consolas,monospace";ctx.textAlign="center";ctx.fillText("N",cx,cy-radius-7);ctx.fillText("S",cx,cy+radius+13);ctx.fillText("W",cx-radius-9,cy+3);ctx.fillText("E",cx+radius+9,cy+3);
    const entities=state.entities||[], hasAlert=(state.alerts||[]).length>0;
    for(const entity of entities){
      const p=point(Number(entity.x_m)||0,Number(entity.y_m)||0);if(Math.hypot(p.x-cx,p.y-cy)>radius+5)continue;
      let color=C.other,glyph="•";if(entity.kind==="person"){color=C.contact;glyph="P";}else if(entity.kind==="vehicle"){color=C.vehicle;glyph="C";}else if(entity.kind==="animal"){color=C.animal;glyph="A";}
      const tracked=!!(state.tracking&&state.tracking.active&&state.tracking.contact===entity.label),alerted=entity.label==="DUSTIN"&&hasAlert;
      ctx.beginPath();ctx.arc(p.x,p.y,tracked||alerted?12:8,0,Math.PI*2);ctx.fillStyle=rgba(color,.17);ctx.fill();ctx.strokeStyle=alerted?C.alert:color;ctx.lineWidth=tracked||alerted?2:1.3;ctx.stroke();
      ctx.fillStyle=color;ctx.font="bold 8px Consolas,monospace";ctx.textAlign="center";ctx.fillText(glyph,p.x,p.y+3);
      ctx.fillStyle="#dce6ef";ctx.font="8px Consolas,monospace";ctx.fillText(entity.label,p.x,p.y+20);
      if(tracked){ctx.setLineDash([3,3]);ctx.strokeStyle=C.contact;ctx.beginPath();ctx.arc(p.x,p.y,17,0,Math.PI*2);ctx.stroke();ctx.setLineDash([]);}
    }
    const drone=state.drone||{x_m:12,y_m:9,scanning:true},dp=point(Number(drone.x_m)||0,Number(drone.y_m)||0);
    ctx.setLineDash([4,5]);ctx.strokeStyle=rgba(C.drone,.5);ctx.lineWidth=1.2;ctx.beginPath();ctx.moveTo(cx,cy);ctx.lineTo(dp.x,dp.y);ctx.stroke();ctx.setLineDash([]);
    if(drone.scanning){const phase=(timestamp/850)%1;for(let ring=0;ring<2;ring++){const progress=(phase+ring*.5)%1;ctx.beginPath();ctx.arc(dp.x,dp.y,8+progress*24,0,Math.PI*2);ctx.strokeStyle=rgba(C.drone,(1-progress)*.8);ctx.lineWidth=1.8;ctx.stroke();}}
    ctx.beginPath();ctx.arc(dp.x,dp.y,7,0,Math.PI*2);ctx.fillStyle=C.drone;ctx.fill();ctx.strokeStyle="#ffe8d4";ctx.lineWidth=1.4;ctx.stroke();
    ctx.strokeStyle="#fff0e4";ctx.beginPath();ctx.moveTo(dp.x-11,dp.y);ctx.lineTo(dp.x+11,dp.y);ctx.stroke();ctx.beginPath();ctx.moveTo(dp.x,dp.y-11);ctx.lineTo(dp.x,dp.y+11);ctx.stroke();
    ctx.fillStyle="#ffb16d";ctx.font="bold 9px Consolas,monospace";ctx.fillText("DRONE",dp.x,dp.y-15);
    ctx.beginPath();ctx.arc(cx,cy,10,0,Math.PI*2);ctx.fillStyle="#143d5b";ctx.fill();ctx.strokeStyle=C.wearer;ctx.lineWidth=2;ctx.stroke();ctx.fillStyle="#e8f5ff";ctx.font="bold 8px Consolas,monospace";ctx.fillText("YOU",cx,cy+23);
    ctx.restore();
    if(state.feed_stale){ctx.fillStyle="rgba(8,15,24,.72)";ctx.fillRect(0,height/2-17,width,34);ctx.fillStyle="#f3c977";ctx.font="bold 11px Consolas,monospace";ctx.textAlign="center";ctx.fillText("STALE FEED · POSITIONS MAY BE OUTDATED",width/2,height/2+4);}
  }
  window.AirballRadar={drawRadar};
})();
