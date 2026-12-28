"""Bounded diagnostic observation selection; validates windows before filtering."""
def select(required,windows,end):
 if not isinstance(windows,(list,tuple)) or not windows:raise ValueError("Missing observation windows")
 previous=min(required)-1
 for pair in windows:
  if not isinstance(pair,(tuple,list)) or len(pair)!=2:raise ValueError("Invalid observation window")
  lo,hi=pair
  if type(lo) is not int or type(hi) is not int or lo<=previous or hi<lo or hi>end:raise ValueError("Invalid observation window bounds")
  if not any(lo<=t<=hi for t in required):raise ValueError("Observation window has no scheduled sample")
  previous=hi
 return {t for t in required if any(lo<=t<=hi for lo,hi in windows)}
