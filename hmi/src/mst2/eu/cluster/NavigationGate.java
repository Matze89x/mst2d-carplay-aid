package mst2.eu.cluster;

import de.vw.mib.bap.mqbab2.common.api.navigation.NavigationService;

/* Wrapper of the stock BAP navigation service (see ClusterNavigation). Everything goes straight to the stock service except the two values the
 * cluster protocol uses to decide who draws the navigation: while the phone owns the cluster they read "fully operable" and "idle".
 * Pure delegation otherwise; the rules are in ClusterRules. */
final class NavigationGate implements NavigationService {
    final NavigationService stock;
    volatile boolean phoneOwnsCluster;

    NavigationGate(NavigationService stock){this.stock=stock;}

    public int getNavigationOperationState(){return ClusterRules.navigationOperationState(phoneOwnsCluster,stock.getNavigationOperationState());}
    public int getNavigationStatus(){return ClusterRules.navigationStatus(phoneOwnsCluster,stock.getNavigationStatus());}

    public void addNavigationServiceListener(de.vw.mib.bap.mqbab2.common.api.navigation.NavigationServiceListener p0, int[] p1){stock.addNavigationServiceListener(p0, p1);}
    public void removeNavigationServiceListener(de.vw.mib.bap.mqbab2.common.api.navigation.NavigationServiceListener p0, int[] p1){stock.removeNavigationServiceListener(p0, p1);}
    public void addHMIEventListener(de.vw.mib.bap.mqbab2.common.api.hmi.HMIEventListener p0, int[] p1){stock.addHMIEventListener(p0, p1);}
    public void removeHMIEventListener(de.vw.mib.bap.mqbab2.common.api.hmi.HMIEventListener p0, int[] p1){stock.removeHMIEventListener(p0, p1);}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationDestinationInfo getNavigationDestinationInfo(){return stock.getNavigationDestinationInfo();}
    public int getKombiMapStatus(){return stock.getKombiMapStatus();}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationCurrentAltitude getNavigationCurrentAltitude(){return stock.getNavigationCurrentAltitude();}
    public java.lang.String getCurrentPositionInfo(){return stock.getCurrentPositionInfo();}
    public int getRouteGuidanceState(){return stock.getRouteGuidanceState();}
    public int getFavoriteDestinationsNumberOfEntries(){return stock.getFavoriteDestinationsNumberOfEntries();}
    public boolean isGPSSignalAvailable(){return stock.isGPSSignalAvailable();}
    public boolean isNavigationDemoModeActive(){return stock.isNavigationDemoModeActive();}
    public boolean isGALRouteGuidanceActive(){return stock.isGALRouteGuidanceActive();}
    public int getActiveMapType(){return stock.getActiveMapType();}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationTimeToDestination getTimeToDestination(){return stock.getTimeToDestination();}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationDistanceToDestination getDistanceToDestination(){return stock.getDistanceToDestination();}
    public java.util.Iterator getManeuverDescriptor(){return stock.getManeuverDescriptor();}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationStopoverInfo getStopoverInfo(){return stock.getStopoverInfo();}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationDistanceToNextManeuver getDistanceToNextManeuver(){return stock.getDistanceToNextManeuver();}
    public int getVoiceGuidanceStatus(){return stock.getVoiceGuidanceStatus();}
    public int getGuidanceAnnouncementActive(){return stock.getGuidanceAnnouncementActive();}
    public java.util.Iterator getLaneGuidance(){return stock.getLaneGuidance();}
    public boolean isSetupLaneGuidanceActive(){return stock.isSetupLaneGuidanceActive();}
    public int getActiveMapView(){return stock.getActiveMapView();}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationSupportedMapViews getSupportedMapViews(){return stock.getSupportedMapViews();}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationMapScale getMapScale(){return stock.getMapScale();}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationSupportedMapTypes getSupportedMapTypes(){return stock.getSupportedMapTypes();}
    public int getActiveMapOrientation(){return stock.getActiveMapOrientation();}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationSupportedMapOrientations getSupportedMapOrientations(){return stock.getSupportedMapOrientations();}
    public int getOnlineNavigationSystem(){return stock.getOnlineNavigationSystem();}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationOnlineNavigationState getOnlineNavigationState(){return stock.getOnlineNavigationState();}
    public int getNumberOfElementsInFavoriteDestinations(){return stock.getNumberOfElementsInFavoriteDestinations();}
    public java.util.Iterator getFavoriteDestinations(){return stock.getFavoriteDestinations();}
    public java.util.Iterator getWindowedFavoriteDestinations(int[] p0){return stock.getWindowedFavoriteDestinations(p0);}
    public java.util.Iterator getWindowedCachedFavoriteDestinations(int[] p0){return stock.getWindowedCachedFavoriteDestinations(p0);}
    public int getTimeToDestinationTimeInfo(){return stock.getTimeToDestinationTimeInfo();}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationRemainingTravelTime getRemainingTravelTime(){return stock.getRemainingTravelTime();}
    public de.vw.mib.bap.mqbab2.common.api.navigation.datatypes.NavigationTurnToInfo getTurnToInfo(){return stock.getTurnToInfo();}
    public boolean getSuggestAlternativeRouteCalculation(){return stock.getSuggestAlternativeRouteCalculation();}
    public int getNumberOfElementsInLastDestinations(){return stock.getNumberOfElementsInLastDestinations();}
    public java.util.Iterator getLastDestinations(){return stock.getLastDestinations();}
    public java.util.Iterator getWindowedLastDestinations(int[] p0){return stock.getWindowedLastDestinations(p0);}
    public java.util.Iterator getWindowedCachedLastDestinations(int[] p0){return stock.getWindowedCachedLastDestinations(p0);}
    public int getCompassInfoAngle(){return stock.getCompassInfoAngle();}
    public int getTMCSymbol(){return stock.getTMCSymbol();}
    public java.util.Iterator getTMCInfos(){return stock.getTMCInfos();}
    public boolean isTMCSignalAvailable(){return stock.isTMCSignalAvailable();}
    public boolean isVISCSignalAvailable(){return stock.isVISCSignalAvailable();}
    public int getNavigationServiceState(){return stock.getNavigationServiceState();}
    public int getKombiMapVisibility(){return stock.getKombiMapVisibility();}
    public int getMapSwitchState(){return stock.getMapSwitchState();}
    public int getMapVisibilityInAbt(){return stock.getMapVisibilityInAbt();}
    public void setMapSwitchState(int p0){stock.setMapSwitchState(p0);}
    public void setVoiceGuidanceStatus(int p0){stock.setVoiceGuidanceStatus(p0);}
    public void repeatLastNavAnnouncement(){stock.repeatLastNavAnnouncement();}
    public void stopCurrentNavAnnouncement(){stock.stopCurrentNavAnnouncement();}
    public void startRouteGuidance(int p0, long p1){stock.startRouteGuidance(p0, p1);}
    public void stopRouteGuidance(){stock.stopRouteGuidance();}
    public void setxUrgentTMCMessageToRead(){stock.setxUrgentTMCMessageToRead();}
    public void setAlternativeRouteCalcSetting(boolean p0){stock.setAlternativeRouteCalcSetting(p0);}
    public void setActiveMapOrientation(int p0){stock.setActiveMapOrientation(p0);}
    public void setMapScaleSteps(int p0){WheelZoom.asked(p0);stock.setMapScaleSteps(p0);}
    public void setMapScaleSteps(int p0, int p1){WheelZoom.asked(p0);stock.setMapScaleSteps(p0, p1);}
    public void setActiveMapType(int p0){stock.setActiveMapType(p0);}
    public void setActiveMapView(int p0){stock.setActiveMapView(p0);}
    public boolean isMapTemporarilyInABT(){return stock.isMapTemporarilyInABT();}
}
