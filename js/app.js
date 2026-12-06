const API_URL='https://script.google.com/macros/s/AKfycbxxtgia3hixejcrkiCPwNLQpF8UgeUGw7vR1diDnELZJSF55RA0QFJ5o_dEkBIbq2CCJg/exec';
class Noeud{constructor(d,n=null){this.data=d;this.next=n}}
class Liste{
  constructor(){this.head=null}
  add(d){this.head=new Noeud(d,this.head)}
  all(){const a=[];for(let c=this.head;c;c=c.next)a.push(c.data);return a}
  find(f){for(let c=this.head;c;c=c.next)if(f(c.data))return c.data}
  remove(f){let p=null;for(let c=this.head;c;p=c,c=c.next)if(f(c.data)){p?p.next=c.next:this.head=c.next;return true}return false}
}
class File{
  constructor(){this.h=this.t=null;this.n=0}
  enq(d){const x=new Noeud(d);this.t?this.t.next=x:this.h=x;this.t=x;this.n++}
  deq(){if(!this.h)return null;const d=this.h.data;this.h=this.h.next;if(!this.h)this.t=null;this.n--;return d}
  all(){const a=[];for(let c=this.h;c;c=c.next)a.push(c.data);return a}
}
class Pile{
  constructor(){this.top=null}
  push(d){this.top=new Noeud(d,this.top)}
  pop(){if(!this.top)return null;const d=this.top.data;this.top=this.top.next;return d}
  all(){const a=[];for(let c=this.top;c;c=c.next)a.push(c.data);return a}
}

const $=s=>document.querySelector(s),LS='gestion_reservations_v1';
// Collez ici l'URL du déploiement Google Apps Script (voir le dossier google-apps-script).
const API_URL='COLLER_ICI_URL_WEB_APP_GOOGLE_APPS_SCRIPT';
let cloudReady=false, cloudBusy=false, lastCloudJSON='';
const DT=n=>n.toFixed(2)+' DT';
const hh=h=>{const m=Math.round(h*60);return String(Math.floor(m/60)).padStart(2,'0')+'h'+String(m%60).padStart(2,'0')};
const dec=t=>{const[a,b]=t.split(':');return +a+ +b/60};
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));

const seed={
  s:[{nom:'Coworking Hub',capacite:40,tarif:15,equip:'Prises multiples, Café, Wi-Fi fibre'},
     {nom:'Salle Carthage',capacite:25,tarif:45,equip:'Visioconférence, Écran géant, Micros'},
     {nom:'Salle Atlas',capacite:10,tarif:25,equip:'Projecteur 4K, Tableau blanc, Wi-Fi'}],
  r:[{id:3,client:'Équipe Tech',salle:'Coworking Hub',date:'2027-01-08',debut:10,fin:13,pers:30,tarif:45,statut:'CONFIRMEE'},
     {id:2,client:'Startup Nova',salle:'Salle Carthage',date:'2026-12-15',debut:14,fin:16.5,pers:20,tarif:112.5,statut:'CONFIRMEE'},
     {id:1,client:'Société Alpha',salle:'Salle Atlas',date:'2026-12-10',debut:9,fin:11,pers:8,tarif:50,statut:'CONFIRMEE'}]
};
const L={s:new Liste(),r:new Liste()},Q=new File(),P=new Pile();
let saved=null;
try{saved=JSON.parse(localStorage.getItem(LS))}catch(e){}
const init=saved||seed;
function hydrate(data){
  L.s=new Liste();L.r=new Liste();Q.h=Q.t=null;Q.n=0;P.top=null;
  [...(data.s||seed.s)].reverse().forEach(x=>L.s.add(x));
  [...(data.r||seed.r)].reverse().forEach(x=>L.r.add(x));
  [...(data.q||[])].forEach(x=>Q.enq(x));
  [...(data.p||[])].reverse().forEach(x=>P.push(x));
}
hydrate(init);
function snapshot(){return{s:L.s.all(),r:L.r.all(),q:Q.all(),p:P.all()}}
function setSyncStatus(message,ok=false){const el=$('#sync-status');if(el){el.textContent=message;el.className=ok?'ok':'warning'}}
async function getCloud(){
  const response=await fetch(API_URL+'?t='+Date.now(),{cache:'no-store'});
  if(!response.ok)throw new Error('Lecture Google Sheets impossible');
  const result=await response.json();
  return result.data||null;
}
async function pushCloud(data){
  const response=await fetch(API_URL,{method:'POST',headers:{'Content-Type':'text/plain;charset=utf-8'},body:JSON.stringify(data)});
  if(!response.ok)throw new Error('Enregistrement Google Sheets impossible');
  return response.json();
}
const save=()=>{
  const data=snapshot();
  try{localStorage.setItem(LS,JSON.stringify(data))}catch(e){}
  if(API_URL.startsWith('https://script.google.com/')||API_URL.startsWith('https://script.googleusercontent.com/')){
    cloudBusy=true;
    pushCloud(data).then(()=>{lastCloudJSON=JSON.stringify(data);setSyncStatus('✓ Synchronisé avec Google Sheets',true)})
      .catch(()=>setSyncStatus('⚠ Erreur de synchronisation. Vérifiez la connexion et l’URL Apps Script.'))
      .finally(()=>{cloudBusy=false});
  }
};
async function boot(){
  if(!API_URL.startsWith('https://script.google.com/')&&!API_URL.startsWith('https://script.googleusercontent.com/')){
    setSyncStatus('Mode local : ajoutez l’URL Apps Script pour partager les données entre les PC.');
    show('dash');return;
  }
  setSyncStatus('Connexion à Google Sheets…');
  try{
    const remote=await getCloud();
    if(remote){hydrate(remote);lastCloudJSON=JSON.stringify(remote)}
    else{hydrate(init);await pushCloud(snapshot());lastCloudJSON=JSON.stringify(snapshot())}
    cloudReady=true;setSyncStatus('✓ Connecté à Google Sheets',true);show('dash');
  }catch(e){setSyncStatus('⚠ Connexion impossible à Google Sheets. Vérifiez le déploiement Apps Script.');show('dash')}
  setInterval(async()=>{
    if(cloudBusy)return;
    try{
      const remote=await getCloud();if(!remote)return;
      const json=JSON.stringify(remote);
      if(json!==lastCloudJSON){hydrate(remote);lastCloudJSON=json;show(tab);setSyncStatus('✓ Données actualisées depuis Google Sheets',true)}
    }catch(e){setSyncStatus('⚠ Synchronisation interrompue')}
  },7000);
}
const nextId=()=>Math.max(Date.now(),Math.max(0,...L.r.all().map(x=>Number(x.id)||0))+1);

function toast(m){const t=$('#toast');t.textContent=m;t.classList.add('on');clearTimeout(toast.k);toast.k=setTimeout(()=>t.classList.remove('on'),3400)}

function valider(r){
  if(r.fin<=r.debut)return"L'heure de fin doit être supérieure à l'heure de début.";
  if(r.pers<=0)return'Le nombre de personnes doit être positif.';
  const s=L.s.find(x=>x.nom===r.salle);
  if(!s)return`Salle « ${r.salle} » introuvable.`;
  if(r.pers>s.capacite)return`Capacité insuffisante : ${s.nom} accepte ${s.capacite} personnes maximum.`;
  if(L.r.find(x=>x.id!==r.id&&x.statut!=='ANNULEE'&&x.salle===r.salle&&x.date===r.date&&r.debut<x.fin&&r.fin>x.debut))
    return`Conflit horaire : ${r.salle} est déjà réservée sur ce créneau le ${r.date}.`;
  r.tarif=s.tarif*(r.fin-r.debut);r.statut='CONFIRMEE';return null;
}

function facture(r){
  const l='='.repeat(40);
  const txt=[l,'        FACTURE DE RESERVATION',l,
    `Reference Reservation : #${r.id}`,`Client                : ${r.client}`,`Salle                 : ${r.salle}`,
    `Date                  : ${r.date}`,`Duree                 : ${(r.fin-r.debut).toFixed(2)} heure(s)`,
    `Montant               : ${DT(r.tarif)}`,l,''].join('\n');
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([txt],{type:'text/plain'}));
  a.download=`facture_${r.id}_${r.client.replace(/[ /\\]/g,'_')}.txt`;a.click();
  toast('Facture générée : '+a.download);
}

function lireForm(f){
  const d=new FormData(f);
  return{id:nextId(),client:d.get('client').trim(),salle:d.get('salle'),date:d.get('date'),
    debut:dec(d.get('debut')),fin:dec(d.get('fin')),pers:+d.get('pers'),tarif:0,statut:''};
}

function reserver(f,attente){
  const r=lireForm(f);
  if(attente){Q.enq({...r,statut:'EN_ATTENTE'});save();toast('Demande ajoutée à la file (FIFO).');return show('file')}
  const err=valider(r);
  if(err){
    if(confirm(err+'\n\nPlacer cette demande dans la file d\'attente ?')){Q.enq({...r,statut:'EN_ATTENTE'});save();toast('Demande ajoutée à la file (FIFO).')}
    else toast('Réservation refusée : '+err);
    return show(tab);
  }
  L.r.add(r);P.push({type:'AJOUT',res:{...r}});save();
  toast(`Réservation #${r.id} confirmée : ${DT(r.tarif)}`);
  if(confirm('Générer la facture maintenant ?'))facture(r);
  show('res');
}

function annuler(id){
  const r=L.r.find(x=>x.id===id);if(!r)return;
  P.push({type:'ANNULATION',res:{...r}});r.statut='ANNULEE';save();toast(`Réservation #${id} annulée.`);show(tab);
}

function traiter(){
  const d=Q.deq();if(!d)return toast("La file d'attente est vide.");
  d.id=nextId();d.statut='';const err=valider(d);
  if(err)toast(`Demande de ${d.client} refusée : ${err}`);
  else{L.r.add(d);P.push({type:'AJOUT',res:{...d}});save();toast(`Demande de ${d.client} validée (#${d.id}, ${DT(d.tarif)}).`)}
  save();show('file');
}

function undo(){
  const a=P.pop();if(!a)return toast("La pile d'historique est vide.");
  if(a.type==='AJOUT'){L.r.remove(x=>x.id===a.res.id);toast(`UNDO : ajout de #${a.res.id} annulé.`)}
  else{const r=L.r.find(x=>x.id===a.res.id);if(r)r.statut=a.res.statut;toast(`UNDO : annulation de #${a.res.id} rétablie.`)}
  save();show(tab);
}
$('#undo').onclick=undo;

function stats(){
  const S=L.s.all().map(s=>({nom:s.nom,ca:0,n:0})),M={};
  L.r.all().filter(r=>r.statut!=='ANNULEE').forEach(r=>{
    const s=S.find(x=>x.nom===r.salle);if(s){s.ca+=r.tarif;s.n++}
    const m=r.date.slice(0,7);M[m]=(M[m]||0)+1;
  });
  return{S,M,pop:[...S].sort((a,b)=>b.n-a.n)};
}

const tabs={
  dash(){
    const{S,M,pop}=stats(),tot=S.reduce((a,s)=>a+s.ca,0),nb=S.reduce((a,s)=>a+s.n,0),mx=Math.max(1,...S.map(s=>s.ca)),mm=Math.max(1,...Object.values(M));
    return`<div class="grid">
      <div class="card kpi"><b>${DT(tot)}</b><span>Chiffre d'affaires total</span></div>
      <div class="card kpi"><b>${nb}</b><span>Réservations actives</span></div>
      <div class="card kpi"><b>${L.s.all().length}</b><span>Salles disponibles</span></div>
      <div class="card kpi"><b>${Q.n}</b><span>Demandes en attente</span></div></div>
    <div class="grid sec">
      <div class="card"><h3>Chiffre d'affaires par salle</h3>${S.map(s=>`<div class="row"><span>${esc(s.nom)}</span><b>${DT(s.ca)}</b></div><div class="bar"><i style="width:${s.ca/mx*100}%"></i></div>`).join('')}</div>
      <div class="card"><h3>Réservations par mois</h3>${Object.keys(M).sort().map(m=>`<div class="row"><span>${m}</span><b>${M[m]}</b></div><div class="bar"><i style="width:${M[m]/mm*100}%"></i></div>`).join('')||'<p class="empty">Aucune réservation active.</p>'}</div>
      <div class="card"><h3>Salles les plus populaires</h3>${pop.map((s,i)=>`<div class="item"><span><b>#${i+1}</b> ${esc(s.nom)}</span><span class="mut">${s.n} résa · ${DT(s.ca)}</span></div>`).join('')}</div></div>`;
  },
  salles(){
    return`<div class="grid">${L.s.all().map(s=>`<div class="card"><h3>${esc(s.nom)}</h3>
      <div class="price">${DT(s.tarif)}<span class="mut"> / heure</span></div>
      <p class="mut">👥 ${s.capacite} personnes max</p><p class="mut" style="margin:6px 0 14px">${esc(s.equip)}</p>
      <button class="btn s m" onclick="majTarif('${esc(s.nom).replace(/'/g,"\\'")}')">Modifier le tarif</button></div>`).join('')}</div>
    <div class="card sec"><h2>Ajouter une salle</h2><form id="fs">
      <label>Nom<input name="nom" required></label><label>Capacité<input name="cap" type="number" min="1" required></label>
      <label>Tarif horaire (DT)<input name="tarif" type="number" min="0.1" step="0.01" required></label>
      <label>Équipements<input name="equip"></label><button class="btn">Ajouter</button></form></div>`;
  },
  res(){
    const opts=L.s.all().map(s=>`<option>${esc(s.nom)}</option>`).join('');
    return`<div class="card"><h2>Nouvelle réservation</h2><form id="fr">
      <label>Client<input name="client" required></label><label>Salle<select name="salle">${opts}</select></label>
      <label>Date<input name="date" type="date" required></label><label>Début<input name="debut" type="time" value="09:00" required></label>
      <label>Fin<input name="fin" type="time" value="11:00" required></label><label>Personnes<input name="pers" type="number" min="1" value="5" required></label>
      <button class="btn">Réserver</button><button type="button" class="btn s" id="att">Mettre en file</button></form></div>
    <div class="card sec"><h2>Toutes les réservations</h2><div class="tw"><table><tr><th>ID</th><th>Client</th><th>Salle</th><th>Date</th><th>Horaire</th><th>Pers.</th><th>Tarif</th><th>Statut</th><th></th></tr>
    ${L.r.all().map(r=>`<tr><td>#${r.id}</td><td>${esc(r.client)}</td><td>${esc(r.salle)}</td><td>${r.date}</td><td>${hh(r.debut)}–${hh(r.fin)}</td><td>${r.pers}</td><td><b>${DT(r.tarif)}</b></td>
    <td><span class="pill ${r.statut}">${r.statut}</span></td><td><button class="btn s m" onclick="facture(L.r.find(x=>x.id==${r.id}))">Facture</button>
    ${r.statut!=='ANNULEE'?`<button class="btn d m" onclick="annuler(${r.id})">Annuler</button>`:''}</td></tr>`).join('')}</table></div></div>`;
  },
  file(){
    const a=Q.all();
    return`<div class="card"><div class="row"><h2>File d'attente (FIFO) — ${Q.n} demande(s)</h2><button class="btn" onclick="traiter()">Traiter la première</button></div>
    ${a.map((d,i)=>`<div class="item"><span><b>Pos ${i+1}</b> · ${esc(d.client)} · ${esc(d.salle)}</span><span class="mut">${d.date} · ${hh(d.debut)}–${hh(d.fin)} · ${d.pers} pers.</span></div>`).join('')||'<p class="empty">La file d\'attente est vide.</p>'}</div>`;
  },
  histo(){
    const a=P.all();
    return`<div class="card"><div class="row"><h2>Historique (LIFO) — ${a.length} action(s)</h2><button class="btn g" onclick="undo()">↶ Annuler la dernière</button></div>
    ${a.map((x,i)=>`<div class="item"><span><b>Sommet −${i+1}</b> · ${x.type==='AJOUT'?'Ajout':'Annulation'} #${x.res.id}</span><span class="mut">${esc(x.res.client)} · ${esc(x.res.salle)}</span></div>`).join('')||'<p class="empty">Aucune action dans la pile.</p>'}</div>`;
  }
};
const names={dash:'Tableau de bord',salles:'Salles',res:'Réservations',file:'File d\'attente',histo:'Historique'};
let tab='dash';

function majTarif(nom){
  const s=L.s.find(x=>x.nom===nom),v=parseFloat(prompt(`Nouveau tarif horaire pour ${nom} (DT) :`,s.tarif));
  if(v>0){s.tarif=v;save();toast('Tarif mis à jour.');show('salles')}
}

function show(t){
  tab=t;
  $('#nav').innerHTML=Object.entries(names).map(([k,v])=>`<button class="${k===t?'on':''}" onclick="show('${k}')">${v}</button>`).join('');
  $('#app').innerHTML=tabs[t]();
  const fs=$('#fs');if(fs)fs.onsubmit=e=>{
    e.preventDefault();const d=new FormData(fs),nom=d.get('nom').trim();
    if(L.s.find(x=>x.nom===nom))return toast('Une salle avec ce nom existe déjà.');
    L.s.add({nom,capacite:+d.get('cap'),tarif:+d.get('tarif'),equip:d.get('equip')||'Standard'});save();toast('Salle ajoutée.');show('salles');
  };
  const fr=$('#fr');if(fr){fr.onsubmit=e=>{e.preventDefault();reserver(fr,false)};$('#att').onclick=()=>fr.reportValidity()&&reserver(fr,true)}
}
boot();
